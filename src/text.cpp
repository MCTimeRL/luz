// Live GXT text-lookup override hook for GTA VI 1.0.2.1 (build 1794606036).
// Hooks two verified text resolution entry points:
//   - 0x015047C0: CTextObject::GetString(void* self, uint8_t fallbackEmpty) -> const char*
//                 ([self + 0x28] = uint32_t gxtHash; called by UI prompt & HUD string getters)
//   - 0x0375D280: LookupGxtText(void* ctx, uint32_t gxtHash, uint8_t flag) -> const char*
//                 (called by HUD::DOES_TEXT_LABEL_EXIST & direct GXT readers)
//
// Design rules:
//   - Zero heap allocations inside hooks (all strings live in pinned fixed char buffers).
//   - Fast atomic bypass (~1 ns) when no overrides are active.
//   - Automatically cleared by LuzHook::reloadPlugins() so Insert hot-reload is 100% safe.
#define LUZHOOK_BUILDING
#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

constexpr uint32_t kBuild1021 = 1794606036u;
constexpr uintptr_t kRvaGetTextString = 0x015047C0u;
constexpr uintptr_t kRvaLookupGxt = 0x0375D280u;
constexpr size_t kMaxHashSlots = 16u;
constexpr size_t kMaxMatchSlots = 12u;
constexpr size_t kMaxTextLen = 96u;
constexpr size_t kMaxMatchLen = 40u;

struct HashSlot {
    uint32_t hash = 0;
    char utf8[kMaxTextLen] = {};
};

struct MatchSlot {
    char orig[kMaxMatchLen] = {};
    char utf8[kMaxTextLen] = {};
    uint32_t loggedHash = 0;
};

using FnGetTextString = const char*(__fastcall*)(void* self, uint8_t fallbackEmpty);
using FnLookupGxt = const char*(__fastcall*)(void* ctx, uint32_t gxtHash, uint8_t flag);

FnGetTextString g_origGetTextString = nullptr;
FnLookupGxt g_origLookupGxt = nullptr;
std::atomic<bool> g_installed{false};
std::atomic<bool> g_active{false};
std::atomic<bool> g_hasHashOverrides{false};
std::atomic<bool> g_captureSubtitles{false};
std::atomic<void*> g_lastLookupCtx{nullptr};
thread_local bool g_inOurGxtLookup = false;

SRWLOCK g_lock = SRWLOCK_INIT;
HashSlot g_hashSlots[kMaxHashSlots]{};
MatchSlot g_matchSlots[kMaxMatchSlots]{};

struct SubtitleSlot {
    uint32_t hash = 0;
    bool pending = false;
    char utf8[256] = {};
};
SubtitleSlot g_subSlot{};
uint32_t g_lastCapturedHash = 0;
char g_lastCapturedText[256] = {};
char g_lookupScratch[384] = {};

bool containsAsciiCI(const char* haystack, const char* needle) {
    if (!haystack || !needle || !needle[0]) return false;
    const size_t nlen = std::strlen(needle);
    for (size_t i = 0; haystack[i]; ++i) {
        size_t j = 0;
        while (j < nlen && haystack[i + j]) {
            unsigned char a = static_cast<unsigned char>(haystack[i + j]);
            unsigned char b = static_cast<unsigned char>(needle[j]);
            if (a >= 'A' && a <= 'Z') a = static_cast<unsigned char>(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = static_cast<unsigned char>(b - 'A' + 'a');
            if (a != b) break;
            ++j;
        }
        if (j == nlen) return true;
    }
    return false;
}

bool safeCopyGxtStringSeh(const char* src, char* dst, size_t dstCap, size_t* outLen) {
    if (!src || !dst || dstCap < 2) return false;
    const auto p = reinterpret_cast<uintptr_t>(src);
    if (p < 0x10000ull || p >= 0x00007FFFFFFFFFFFull) return false;
    __try {
        size_t i = 0;
        while (i + 1 < dstCap) {
            const char c = src[i];
            if (c == '\0') break;
            dst[i++] = c;
        }
        dst[i] = '\0';
        if (outLen) *outLen = i;
        return i > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        dst[0] = '\0';
        if (outLen) *outLen = 0;
        return false;
    }
}

void maybeRecordSubtitle(uint32_t hash, const char* raw) {
    if (!raw || !g_captureSubtitles.load(std::memory_order_relaxed) || g_inOurGxtLookup) return;
    char buf[256]{};
    size_t len = 0;
    if (!safeCopyGxtStringSeh(raw, buf, sizeof(buf), &len)) return;
    if (len < 10 || len > 220) return;
    if (buf[0] == '~' || buf[0] == '$') return;
    bool hasSpace = false;
    for (size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(buf[i]);
        if (c == ' ') hasSpace = true;
        else if (c < 0x20 || c == '_' || c == '<' || c == '>') return;
    }
    if (!hasSpace) return;
    if (containsAsciiCI(buf, "luzlink") || containsAsciiCI(buf, "fps") || containsAsciiCI(buf, "ms)") ||
        containsAsciiCI(buf, "hold ") || containsAsciiCI(buf, "halten") || containsAsciiCI(buf, "press ") ||
        containsAsciiCI(buf, "drücke") || containsAsciiCI(buf, "waypoint")) {
        return;
    }

    AcquireSRWLockExclusive(&g_lock);
    const bool dup = (hash != 0 && hash == g_lastCapturedHash) || std::strcmp(buf, g_lastCapturedText) == 0;
    if (!dup) {
        g_lastCapturedHash = hash;
        strncpy_s(g_lastCapturedText, sizeof(g_lastCapturedText), buf, _TRUNCATE);
        g_subSlot.hash = hash;
        strncpy_s(g_subSlot.utf8, sizeof(g_subSlot.utf8), buf, _TRUNCATE);
        g_subSlot.pending = true;
    }
    ReleaseSRWLockExclusive(&g_lock);
}

bool asciiEqIgnoreCase(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        unsigned char ca = static_cast<unsigned char>(*a++);
        unsigned char cb = static_cast<unsigned char>(*b++);
        if (ca >= 'A' && ca <= 'Z') ca = static_cast<unsigned char>(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = static_cast<unsigned char>(cb - 'A' + 'a');
        if (ca != cb) return false;
    }
    return *a == '\0' && *b == '\0';
}

uint32_t readTextObjHashSeh(void* self) {
    if (!self) return 0;
    const auto p = reinterpret_cast<uintptr_t>(self);
    if (p < 0x10000ull || p >= 0x00007FFFFFFFFFFFull) return 0;
    __try {
        return *reinterpret_cast<const uint32_t*>(p + 0x28u);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

const char* findHashOverrideLocked(uint32_t h) {
    if (h == 0) return nullptr;
    for (const auto& s : g_hashSlots) {
        if (s.hash == h && s.utf8[0] != '\0') return s.utf8;
    }
    return nullptr;
}

const char* findMatchOverrideLocked(const char* orig, uint32_t gxtHash, bool* shouldLog, char* logOrig,
                                    char* logRepl) {
    if (!orig || !orig[0]) return nullptr;
    for (auto& s : g_matchSlots) {
        if (s.orig[0] != '\0' && s.utf8[0] != '\0' && asciiEqIgnoreCase(orig, s.orig)) {
            if (gxtHash != 0 && s.loggedHash == 0 && shouldLog) {
                s.loggedHash = gxtHash;
                *shouldLog = true;
                strncpy_s(logOrig, kMaxMatchLen, orig, _TRUNCATE);
                strncpy_s(logRepl, kMaxTextLen, s.utf8, _TRUNCATE);
            }
            return s.utf8;
        }
    }
    return nullptr;
}

const char* __fastcall hkGetTextString(void* self, uint8_t fallbackEmpty) {
    const bool act = g_active.load(std::memory_order_acquire);
    const bool hasH = g_hasHashOverrides.load(std::memory_order_acquire);
    const bool capSub = g_captureSubtitles.load(std::memory_order_relaxed);
    if (!act && !hasH && !capSub) return g_origGetTextString(self, fallbackEmpty);

    const uint32_t h = readTextObjHashSeh(self);
    if (hasH && h != 0) {
        AcquireSRWLockShared(&g_lock);
        const char* rep = findHashOverrideLocked(h);
        ReleaseSRWLockShared(&g_lock);
        if (rep) return rep;
    }

    const char* orig = g_origGetTextString(self, fallbackEmpty);
    if (capSub && orig) maybeRecordSubtitle(h, orig);
    if (!act || !orig || !orig[0]) return orig;

    bool doLog = false;
    char logOrig[kMaxMatchLen] = {};
    char logRepl[kMaxTextLen] = {};
    AcquireSRWLockShared(&g_lock);
    const char* rep = findMatchOverrideLocked(orig, h, &doLog, logOrig, logRepl);
    ReleaseSRWLockShared(&g_lock);
    if (doLog) {
        lhLog("textOverride: auto-matched GXT 0x%08X (\"%s\" -> \"%s\")", h, logOrig, logRepl);
    }
    return rep ? rep : orig;
}

const char* __fastcall hkLookupGxt(void* ctx, uint32_t gxtHash, uint8_t flag) {
    if (ctx) g_lastLookupCtx.store(ctx, std::memory_order_release);
    const bool act = g_active.load(std::memory_order_acquire);
    const bool hasH = g_hasHashOverrides.load(std::memory_order_acquire);
    const bool capSub = g_captureSubtitles.load(std::memory_order_relaxed);
    if (!act && !hasH && !capSub) return g_origLookupGxt(ctx, gxtHash, flag);

    if (hasH && gxtHash != 0) {
        AcquireSRWLockShared(&g_lock);
        const char* rep = findHashOverrideLocked(gxtHash);
        ReleaseSRWLockShared(&g_lock);
        if (rep) return rep;
    }

    const char* orig = g_origLookupGxt(ctx, gxtHash, flag);
    if (capSub && orig) maybeRecordSubtitle(gxtHash, orig);
    if (!act || !orig || !orig[0]) return orig;

    bool doLog = false;
    char logOrig[kMaxMatchLen] = {};
    char logRepl[kMaxTextLen] = {};
    AcquireSRWLockShared(&g_lock);
    const char* rep = findMatchOverrideLocked(orig, gxtHash, &doLog, logOrig, logRepl);
    ReleaseSRWLockShared(&g_lock);
    if (doLog) {
        lhLog("textOverride: auto-matched GXT 0x%08X (\"%s\" -> \"%s\")", gxtHash, logOrig, logRepl);
    }
    return rep ? rep : orig;
}

}  // namespace

LH_API BOOL textOverrideInit() {
    if (g_installed.load(std::memory_order_acquire)) return TRUE;
    if (getGameVersion() != kBuild1021) return FALSE;
    uint8_t* base = gameBase();
    if (!base) return FALSE;

    void* tGet = base + kRvaGetTextString;
    void* tLook = base + kRvaLookupGxt;
    if (MH_CreateHook(tGet, reinterpret_cast<void*>(&hkGetTextString),
                      reinterpret_cast<void**>(&g_origGetTextString)) != MH_OK) {
        lhLog("textOverride: MH_CreateHook(0x%llX) failed", static_cast<unsigned long long>(kRvaGetTextString));
        return FALSE;
    }
    if (MH_CreateHook(tLook, reinterpret_cast<void*>(&hkLookupGxt),
                      reinterpret_cast<void**>(&g_origLookupGxt)) != MH_OK) {
        MH_RemoveHook(tGet);
        lhLog("textOverride: MH_CreateHook(0x%llX) failed", static_cast<unsigned long long>(kRvaLookupGxt));
        return FALSE;
    }
    if (MH_EnableHook(tGet) != MH_OK || MH_EnableHook(tLook) != MH_OK) {
        MH_DisableHook(tGet);
        MH_DisableHook(tLook);
        MH_RemoveHook(tGet);
        MH_RemoveHook(tLook);
        lhLog("textOverride: MH_EnableHook failed");
        return FALSE;
    }
    g_installed.store(true, std::memory_order_release);
    lhLog("textOverride: active on build %u (0x%llX + 0x%llX)", kBuild1021,
          static_cast<unsigned long long>(kRvaGetTextString), static_cast<unsigned long long>(kRvaLookupGxt));
    return TRUE;
}

LH_API void textOverrideSetHash(uint32_t gxtHash, const char* utf8) {
    if (gxtHash == 0) return;
    AcquireSRWLockExclusive(&g_lock);
    const bool remove = (!utf8 || !utf8[0]);
    int freeIdx = -1;
    int hitIdx = -1;
    for (int i = 0; i < static_cast<int>(kMaxHashSlots); ++i) {
        if (g_hashSlots[i].hash == gxtHash) {
            hitIdx = i;
            break;
        }
        if (g_hashSlots[i].hash == 0 && freeIdx < 0) freeIdx = i;
    }
    if (remove) {
        if (hitIdx >= 0) {
            g_hashSlots[hitIdx].hash = 0;
            g_hashSlots[hitIdx].utf8[0] = '\0';
        }
    } else {
        const int idx = hitIdx >= 0 ? hitIdx : freeIdx;
        if (idx >= 0) {
            g_hashSlots[idx].hash = gxtHash;
            strncpy_s(g_hashSlots[idx].utf8, kMaxTextLen, utf8, _TRUNCATE);
        }
    }
    bool any = false;
    for (const auto& s : g_hashSlots) {
        if (s.hash != 0 && s.utf8[0] != '\0') {
            any = true;
            break;
        }
    }
    g_hasHashOverrides.store(any, std::memory_order_release);
    ReleaseSRWLockExclusive(&g_lock);
}

LH_API void textOverrideSetMatch(const char* origUtf8, const char* replacementUtf8) {
    if (!origUtf8 || !origUtf8[0]) return;
    AcquireSRWLockExclusive(&g_lock);
    const bool remove = (!replacementUtf8 || !replacementUtf8[0]);
    int freeIdx = -1;
    int hitIdx = -1;
    for (int i = 0; i < static_cast<int>(kMaxMatchSlots); ++i) {
        if (g_matchSlots[i].orig[0] != '\0' && asciiEqIgnoreCase(g_matchSlots[i].orig, origUtf8)) {
            hitIdx = i;
            break;
        }
        if (g_matchSlots[i].orig[0] == '\0' && freeIdx < 0) freeIdx = i;
    }
    if (remove) {
        if (hitIdx >= 0) {
            g_matchSlots[hitIdx].orig[0] = '\0';
            g_matchSlots[hitIdx].utf8[0] = '\0';
            g_matchSlots[hitIdx].loggedHash = 0;
        }
    } else {
        const int idx = hitIdx >= 0 ? hitIdx : freeIdx;
        if (idx >= 0) {
            strncpy_s(g_matchSlots[idx].orig, kMaxMatchLen, origUtf8, _TRUNCATE);
            strncpy_s(g_matchSlots[idx].utf8, kMaxTextLen, replacementUtf8, _TRUNCATE);
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

LH_API void textOverrideSetActive(BOOL active) {
    g_active.store(active != FALSE, std::memory_order_release);
}

LH_API void textOverrideClear() {
    g_active.store(false, std::memory_order_release);
    g_hasHashOverrides.store(false, std::memory_order_release);
    g_captureSubtitles.store(false, std::memory_order_release);
    AcquireSRWLockExclusive(&g_lock);
    for (auto& s : g_hashSlots) {
        s.hash = 0;
        s.utf8[0] = '\0';
    }
    for (auto& s : g_matchSlots) {
        s.orig[0] = '\0';
        s.utf8[0] = '\0';
        s.loggedHash = 0;
    }
    g_subSlot = SubtitleSlot{};
    g_lastCapturedHash = 0;
    g_lastCapturedText[0] = '\0';
    ReleaseSRWLockExclusive(&g_lock);
}

LH_API const char* textLookupGxtHash(uint32_t gxtHash) {
    if (gxtHash == 0 || !g_installed.load(std::memory_order_acquire) || !g_origLookupGxt) return nullptr;
    void* ctx = g_lastLookupCtx.load(std::memory_order_acquire);
    if (!ctx) return nullptr;

    g_inOurGxtLookup = true;
    const char* raw = nullptr;
    __try {
        raw = g_origLookupGxt(ctx, gxtHash, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        raw = nullptr;
    }
    g_inOurGxtLookup = false;
    if (!raw) return nullptr;

    size_t len = 0;
    if (!safeCopyGxtStringSeh(raw, g_lookupScratch, sizeof(g_lookupScratch), &len) || len == 0) return nullptr;
    return g_lookupScratch;
}

LH_API void textCaptureSubtitles(BOOL enable) {
    g_captureSubtitles.store(enable != FALSE, std::memory_order_release);
}

LH_API int textPopRecentSubtitle(uint32_t* outHash, char* outUtf8, int capUtf8) {
    if (outHash) *outHash = 0;
    if (outUtf8 && capUtf8 > 0) outUtf8[0] = '\0';
    AcquireSRWLockExclusive(&g_lock);
    if (!g_subSlot.pending || g_subSlot.utf8[0] == '\0') {
        ReleaseSRWLockExclusive(&g_lock);
        return 0;
    }
    if (outHash) *outHash = g_subSlot.hash;
    const int len = static_cast<int>(std::strlen(g_subSlot.utf8));
    if (outUtf8 && capUtf8 > 0) strncpy_s(outUtf8, static_cast<size_t>(capUtf8), g_subSlot.utf8, _TRUNCATE);
    g_subSlot.pending = false;
    ReleaseSRWLockExclusive(&g_lock);
    return len;
}
