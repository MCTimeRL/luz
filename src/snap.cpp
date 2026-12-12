// Before / after: what an action changes. "snap A", do something in the game (a menu option, a mission step, a native
// from the console), "snap B", "diff A B": every value that changed.
//
// A snapshot holds
// - every named getter the game has (GET_ / IS_ / HAS_ / DOES_ / CAN_, an int, float, bool, hash or vector back) that
//   takes nothing, an entity, or an entity and bools (false): asked about the player ped, or the entity given;
// - memory ranges the snap names (@ADDR [BYTES]), compared as dwords (int and float).
// Unnamed natives are left out: what they do is not known, a "getter" among them may change something.
//
// Console commands (script fiber):
//   snap NAME [ENTITY] [@ADDR [BYTES]]...   take one (ENTITY: me, veh, $n, a handle; default me)
//   snap                                    list the snapshots
//   diff A [B]                              the changes from A to B (or to now), all of them also in LuzDiff.log
#define LUZHOOK_BUILDING
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

struct Value {
    char type;      // i f b h v
    uint64_t c[3];  // the cells
};
struct Range {
    uint64_t addr;
    std::vector<uint8_t> bytes;  // empty: not readable
};
struct Snap {
    std::string name;
    uint64_t entity;
    ULONGLONG at;
    std::map<uint64_t, Value> values;  // by native id
    std::vector<Range> ranges;
    int faulted = 0;
};

std::vector<Snap> g_snaps;
constexpr size_t kMaxSnaps = 16;
constexpr uint64_t kMaxRange = 4096;

bool getterName(const char* n) {
    if (*n == '_') n++;
    for (const char* p : {"GET_", "IS_", "HAS_", "DOES_", "CAN_"})
        if (strncmp(n, p, strlen(p)) == 0) return true;
    return false;
}

// Getters whose answer moves on its own every call, or that hand out something new: no use in a diff.
bool noisy(const char* n) {
    for (const char* s : {"RANDOM", "NEXT_", "_ASYNC", "GAME_TIMER", "FRAME_TIME", "FRAME_COUNT", "NETWORK_TIME", "_CLOUD_",
                          "POSIX", "SYSTEM_TIME", "UTC_TIME"})
        if (strstr(n, s)) return true;
    return false;
}

bool probeable(const NativeInfo& n) {
    if (!n.name || strncmp(n.name, "_0x", 3) == 0 || !getterName(n.name) || noisy(n.name)) return false;
    if (!*n.ret || !strchr("ifbhv", *n.ret) || n.ret[1]) return false;
    const char* p = n.params;
    if (*p == 'e') p++;
    for (; *p; p++)
        if (*p != 'b') return false;
    return true;
}

bool takeValues(Snap& s) {
    size_t count;
    const NativeInfo* t = nativeTable(&count);
    for (size_t i = 0; i < count; i++) {
        const NativeInfo& n = t[i];
        if (!probeable(n) || !nativeHandler(n.id)) continue;
        nativeInit(n.id);
        for (const char* p = n.params; *p; p++) nativePush64(*p == 'e' ? s.entity : 0);
        uint64_t* r = nativeCallUncounted();
        if (nativeLastFault()) { s.faulted++; continue; }
        Value v{*n.ret, {r[0], r[1], r[2]}};
        s.values[n.id] = v;
    }
    return true;
}

bool readRange(uint64_t addr, size_t n, std::vector<uint8_t>& out) {
    out.resize(n);
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(addr), out.data(), n, &got) || got != n) {
        out.clear();
        return false;
    }
    return true;
}

float asFloat(uint64_t c) {
    float f;
    auto lo = static_cast<uint32_t>(c);
    memcpy(&f, &lo, 4);
    return f;
}

std::string show(const Value& v) {
    char b[96];
    switch (v.type) {
    case 'f': snprintf(b, sizeof(b), "%g", asFloat(v.c[0])); break;
    case 'b': snprintf(b, sizeof(b), "%s", static_cast<uint32_t>(v.c[0]) ? "true" : "false"); break;
    case 'h': snprintf(b, sizeof(b), "0x%08X", static_cast<uint32_t>(v.c[0])); break;
    case 'v': snprintf(b, sizeof(b), "%.2f %.2f %.2f", asFloat(v.c[0]), asFloat(v.c[1]), asFloat(v.c[2])); break;
    default: snprintf(b, sizeof(b), "%d", static_cast<int32_t>(v.c[0])); break;
    }
    return b;
}

bool same(const Value& a, const Value& b) {
    const int cells = a.type == 'v' ? 3 : 1;
    for (int i = 0; i < cells; i++) {
        if (a.type == 'f' || a.type == 'v') {
            if (std::fabs(asFloat(a.c[i]) - asFloat(b.c[i])) > 1e-4f) return false;
        } else if (static_cast<uint32_t>(a.c[i]) != static_cast<uint32_t>(b.c[i])) {
            return false;
        }
    }
    return true;
}

Snap* find(const std::string& name) {
    for (auto& s : g_snaps)
        if (_stricmp(s.name.c_str(), name.c_str()) == 0) return &s;
    return nullptr;
}

bool parseU64(const std::string& t, uint64_t& out) {
    if (t.empty()) return false;
    char* end = nullptr;
    out = strtoull(t.c_str(), &end, 0);
    return end && !*end;
}

}  // namespace

// Fills SNAP from what the game says now; LINES gets what happened. Script fiber only.
std::vector<std::pair<std::string, bool>> snapCommand(const std::vector<std::string>& t,
                                                      bool (*entityOf)(const std::string&, uint64_t&)) {
    std::vector<std::pair<std::string, bool>> out;
    auto say = [&](const std::string& s, bool ok = true) { out.push_back({s, ok}); };
    const bool isDiff = _stricmp(t[0].c_str(), "diff") == 0;

    if (!isDiff) {
        if (t.size() < 2) {
            if (g_snaps.empty()) say("no snapshots: snap NAME [ENTITY] [@ADDR [BYTES]]...", false);
            for (auto& s : g_snaps) {
                char b[160];
                snprintf(b, sizeof(b), "%s: %zu values, %zu memory ranges, %.0f s ago", s.name.c_str(), s.values.size(),
                         s.ranges.size(), (GetTickCount64() - s.at) / 1000.0);
                say(b);
            }
            return out;
        }
        Snap s;
        s.name = t[1];
        s.at = GetTickCount64();
        if (!entityOf("me", s.entity)) s.entity = 0;
        for (size_t i = 2; i < t.size(); i++) {
            if (t[i][0] == '@') {
                Range r{};
                uint64_t n = 256;
                if (!parseU64(t[i].substr(1), r.addr)) return say("not an address: " + t[i], false), out;
                if (i + 1 < t.size() && t[i + 1][0] != '@' && parseU64(t[i + 1], n)) i++;
                n = std::clamp<uint64_t>(n, 4, kMaxRange) & ~3ull;
                if (!readRange(r.addr, static_cast<size_t>(n), r.bytes)) say("not readable: " + t[i] + " (kept as empty)", false);
                s.ranges.push_back(std::move(r));
            } else if (!entityOf(t[i], s.entity)) {
                return say("not an entity: " + t[i] + " (me, veh, $n or a handle)", false), out;
            }
        }
        takeValues(s);
        char b[200];
        snprintf(b, sizeof(b), "snapshot %s: %zu getters on entity 0x%llX, %zu memory ranges%s", s.name.c_str(),
                 s.values.size(), static_cast<unsigned long long>(s.entity), s.ranges.size(),
                 s.faulted ? (" (" + std::to_string(s.faulted) + " getters faulted, left out)").c_str() : "");
        say(b);
        if (Snap* old = find(s.name)) *old = std::move(s);
        else {
            if (g_snaps.size() == kMaxSnaps) g_snaps.erase(g_snaps.begin());
            g_snaps.push_back(std::move(s));
        }
        return out;
    }

    if (t.size() < 2) return say("diff A [B]   (B left out: compared to now)", false), out;
    Snap* a = find(t[1]);
    if (!a) return say("no snapshot " + t[1], false), out;
    Snap now;
    Snap* b = nullptr;
    if (t.size() > 2) {
        b = find(t[2]);
        if (!b) return say("no snapshot " + t[2], false), out;
    } else {
        now.name = "now";
        now.entity = a->entity;
        now.at = GetTickCount64();
        for (const Range& r : a->ranges) {
            Range n{r.addr, {}};
            readRange(r.addr, r.bytes.size() ? r.bytes.size() : 256, n.bytes);
            now.ranges.push_back(std::move(n));
        }
        takeValues(now);
        b = &now;
    }

    std::vector<std::string> lines;
    for (auto& [id, va] : a->values) {
        auto it = b->values.find(id);
        if (it == b->values.end() || same(va, it->second)) continue;
        const NativeInfo* n = nativeInfo(id);
        lines.push_back(std::string(n ? n->name : "?") + ": " + show(va) + " -> " + show(it->second));
    }
    for (size_t i = 0; i < a->ranges.size() && i < b->ranges.size(); i++) {
        const Range &ra = a->ranges[i], &rb = b->ranges[i];
        const size_t n = std::min(ra.bytes.size(), rb.bytes.size());
        for (size_t o = 0; o + 4 <= n; o += 4) {
            uint32_t x, y;
            memcpy(&x, ra.bytes.data() + o, 4);
            memcpy(&y, rb.bytes.data() + o, 4);
            if (x == y) continue;
            float fx, fy;
            memcpy(&fx, &x, 4);
            memcpy(&fy, &y, 4);
            char l[200];
            snprintf(l, sizeof(l), "0x%llX+0x%03zX: %d -> %d  (0x%08X -> 0x%08X, %g -> %g)",
                     static_cast<unsigned long long>(ra.addr), o, static_cast<int32_t>(x), static_cast<int32_t>(y), x, y,
                     fx, fy);
            lines.push_back(l);
        }
    }

    char head[200];
    snprintf(head, sizeof(head), "diff %s -> %s over %.1f s: %zu changes", a->name.c_str(), b->name.c_str(),
             (b->at > a->at ? b->at - a->at : a->at - b->at) / 1000.0, lines.size());
    if (FILE* f = _wfsopen((lhDevDir() + L"\\LuzDiff.log").c_str(), L"a", _SH_DENYNO)) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(f, "[%04d-%02d-%02d %02d:%02d:%02d] %s\n", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                head);
        for (auto& l : lines) fprintf(f, "  %s\n", l.c_str());
        fclose(f);
    }
    say(head);
    const size_t shown = std::min<size_t>(lines.size(), 30);
    for (size_t i = 0; i < shown; i++) say("  " + lines[i]);
    if (lines.size() > shown) say("  ... " + std::to_string(lines.size() - shown) + " more in LuzDiff.log");
    return out;
}

// Tests: the getters a snapshot would ask, by name.
std::vector<std::string> snapGettersForTest() {
    size_t count;
    const NativeInfo* t = nativeTable(&count);
    std::vector<std::string> v;
    for (size_t i = 0; i < count; i++)
        if (probeable(t[i])) v.push_back(t[i].name);
    return v;
}
