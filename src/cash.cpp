// Story cash to an exact amount (setStoryCash, the console's `cash N`).
//
// The cash is no native value: it is the inventory item currency_cash (joaat 0x7C407083), and
// _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID (handler 0x3E8A820, docs/MONEY-LOOKS-MOVEMENT.md 1) adds up its
// entries. Read offline from build 1.0.2.1: the walk (0x3EA75E0, callback 0x3EA76E0) finds an entry with 0x2EB6CA0,
// which compares the dword at [[entry + 0x38] + 8] with the item key (and [entry + 0x40] with a filter it is given),
// and adds the int64 at [entry + 0x18]. There is no native that writes it.
//
// So: find the entries, prove which ones the player's count is made of, and write their amounts.
//   1. In the background, two passes over the game's memory: every dword 0x7C407083 at an 8-aligned + 8 marks an item
//      definition that may be cash's; then every 8-aligned qword that points at one of them, 0x38 into an entry.
//   2. On the script thread (the game's thread, where natives run): each candidate entry's amount + 1, the native
//      asked again, the amount put back. An entry the count went up with is one of the player's.
//   3. The amount is written into those entries (the pocket's first, by [entry + 0x40]) and the native asked: it must
//      say the amount wanted, or the old amounts go back.
// The entries are kept and checked again before each use ([[entry + 0x38] + 8] still cash's); a stale one starts a
// new search. No cash at all may mean no entry: the story cheat then makes one first.
#define LUZHOOK_BUILDING
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

constexpr uint32_t kCashItem = 0x7C407083;     // currency_cash
constexpr uint32_t kPocket = 0xA20ABAC2;       // joaat("pocket") — carried-cash container (green HUD)
constexpr uint32_t kPocketLegacy = 0x7B78A969; // legacy pocket hash alias accepted in callers
constexpr uint32_t kBankChecking = 0x33D93B8C; // joaat("bank_checking") — BuckMe checking account (purple HUD)
constexpr uint32_t kBankBuckMeToast = 0x3EB4E114; // joaat("buckme") toast/container alias
constexpr uint32_t kBankSavings = 0x3CC125DE;  // joaat("bank_savings")
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;
constexpr uint64_t kInventoryOfPed = 0x5C09919CEC2DCB5Dull;
constexpr uint64_t kItemCount = 0x0368842118780FA2ull;
constexpr uint64_t kGetCharacterRootGuid = 0x3A4F8A203A40DC55ull;
constexpr uint64_t kGetGuidFromItemId = 0xE7A37576779202C1ull;
constexpr uint64_t kItemCountWithGuid = 0xFDC7DDEE3681F2DCull;
constexpr uint32_t kBuild = 1794606036;
constexpr long long kMost = 999999999;
// Build 1.0.2.1 O(1) inventory & fwui binding RVAs (verified in docs/research/ysc-natives-1.0.2.1.md).
constexpr uint32_t kRvaInvMgrPtr = 0x0A922BD8u;
constexpr uint32_t kRvaInvGetById = 0x00B44D50u;
constexpr uint32_t kRvaInvFindEntry = 0x00D302C0u;
constexpr uint32_t kRvaUiBindingRoots = 0x09E24948u;

struct Region {
    uint64_t lo, hi;
};

std::mutex g_lock;
std::vector<uint64_t> g_candidates;  // entries the search found (step 1)
std::vector<uint64_t> g_entries;     // the player's (step 2)
std::atomic<int> g_search{0};        // 0 none, 1 running, 2 done
std::atomic<bool> g_proven{false};
ULONGLONG g_searchedAt;

// OV-26b: canonical user-mode range check only (no VirtualQuery on hot reads/writes; rd/wr64 run under __try/__except).
bool readable(uint64_t p, size_t n) {
    return p >= 0x10000ull && n != 0 && p + n > p && p + n <= 0x00007FFFFFFFFFFFull;
}

template <class T>
bool rd(uint64_t p, T& out) {
    if (!readable(p, sizeof(T))) return false;
    __try {
        memcpy(&out, reinterpret_cast<void*>(p), sizeof(T));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool wr64(uint64_t p, long long v) {
    if (!readable(p, 8)) return false;
    __try {
        *reinterpret_cast<volatile long long*>(p) = v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Whether ENTRY is (still) an entry of cash: its definition's key is cash's.
bool isCashEntry(uint64_t entry) {
    uint64_t def = 0;
    uint32_t key = 0;
    long long amount = 0;
    return rd(entry + 0x38, def) && def && rd(def + 8, key) && key == kCashItem && rd(entry + 0x18, amount) &&
           amount >= 0 && amount <= 1000000000000ll;
}

std::vector<Region> regions(bool writableOnly) {
    std::vector<Region> out;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t p = 0x10000; p < 0x7FFFFFFF0000ull; p += mi.RegionSize) {
        if (!VirtualQuery(reinterpret_cast<void*>(p), &mi, sizeof(mi))) break;
        const DWORD prot = mi.Protect & 0xFF;
        const bool rw = prot == PAGE_READWRITE || prot == PAGE_EXECUTE_READWRITE;
        const bool r = rw || prot == PAGE_READONLY || prot == PAGE_EXECUTE_READ;
        // Not: guard pages, and uncached or write-combined memory (the GPU's: slow to read, and never cash).
        if (mi.State == MEM_COMMIT && !(mi.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE)) &&
            (writableOnly ? rw : r))
            out.push_back({reinterpret_cast<uint64_t>(mi.BaseAddress), reinterpret_cast<uint64_t>(mi.BaseAddress) + mi.RegionSize});
    }
    return out;
}

// Calls F(address, qword) for every 8-aligned qword of R; false when the region went away under it.
template <class F>
bool scanRegion(const Region& r, F&& f) {
    __try {
        for (uint64_t p = r.lo; p + 8 <= r.hi; p += 8) f(p, *reinterpret_cast<const uint64_t*>(p));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void search() {
    const ULONGLONG t0 = GetTickCount64();
    // 1. Definitions: a dword 0x7C407083 at +8 of an 8-aligned address (the low half of the qword at +8).
    std::vector<uint64_t> defs;
    for (const Region& r : regions(false))
        scanRegion(r, [&](uint64_t p, uint64_t v) {
            if (static_cast<uint32_t>(v) == kCashItem && p - 8 >= r.lo && defs.size() < 4096) defs.push_back(p - 8);
        });
    std::sort(defs.begin(), defs.end());
    defs.erase(std::unique(defs.begin(), defs.end()), defs.end());
    // 2. Entries: a qword that points at one of them, at +0x38. A bitmap over address bits 3..18 lets nearly every
    // qword through with one test.
    std::vector<uint64_t> found;
    if (!defs.empty()) {
        std::vector<uint64_t> bits(65536 / 64);
        for (uint64_t d : defs) bits[(d >> 3 & 0xFFFF) / 64] |= 1ull << ((d >> 3 & 0xFFFF) % 64);
        const uint64_t lo = defs.front(), hi = defs.back();
        for (const Region& r : regions(true))
            scanRegion(r, [&](uint64_t p, uint64_t v) {
                if (v < lo || v > hi || (v & 7)) return;
                const uint64_t b = v >> 3 & 0xFFFF;
                if (!(bits[b / 64] >> (b % 64) & 1)) return;
                if (!std::binary_search(defs.begin(), defs.end(), v)) return;
                if (p >= r.lo + 0x38 && found.size() < 256) found.push_back(p - 0x38);
            });
    }
    std::vector<uint64_t> keep;
    for (uint64_t e : found)
        if (isCashEntry(e)) keep.push_back(e);
    lhLog("cash: searched %llu ms: %zu definitions, %zu entries of cash", GetTickCount64() - t0, defs.size(),
          keep.size());
    std::lock_guard<std::mutex> l(g_lock);
    g_candidates = std::move(keep);
    g_search = 2;
}

long long callCount() {
    nativeInit(kPlayerPedId);
    const uint64_t* pedRet = nativeCall();
    const uint64_t ped0 = pedRet[0], ped1 = pedRet[1];
    if (!ped0) return 0;
    nativeInit(kInventoryOfPed);
    nativePush64(ped0);
    nativePush64(ped1);
    const uint64_t inv = static_cast<uint32_t>(nativeCall()[0]);
    if (inv == 0 || inv == 0xFFFFFFFFu) return 0;
    nativeInit(kItemCount);
    nativePush64(inv);
    nativePush64(kCashItem);
    nativePush64(1);
    return static_cast<long long>(nativeCall()[0]);
}

// Step 2, on the script thread: which candidates the player's count is made of. The pocket's first.
void prove() {
    std::vector<uint64_t> cands;
    {
        std::lock_guard<std::mutex> l(g_lock);
        cands = g_candidates;
    }
    const long long total = callCount();
    std::vector<uint64_t> mine;
    for (uint64_t e : cands) {
        long long old = 0;
        if (!isCashEntry(e) || !rd(e + 0x18, old)) continue;
        if (!wr64(e + 0x18, old + 1)) continue;
        const long long now = callCount();
        wr64(e + 0x18, old);
        if (now == total + 1) mine.push_back(e);
    }
    std::stable_sort(mine.begin(), mine.end(), [](uint64_t a, uint64_t b) {
        uint32_t ca = 0, cb = 0;
        rd(a + 0x40, ca);
        rd(b + 0x40, cb);
        return (ca == kPocket) > (cb == kPocket);
    });
    lhLog("cash: %zu of %zu entries count for the player (total $%lld)", mine.size(), cands.size(), total);
    std::lock_guard<std::mutex> l(g_lock);
    g_entries = std::move(mine);
    g_proven = true;
}

bool entriesValid() {
    std::lock_guard<std::mutex> l(g_lock);
    if (g_entries.empty()) return false;
    for (uint64_t e : g_entries)
        if (!isCashEntry(e)) return false;
    return true;
}

void startSearch() {
    if (g_search == 1) return;
    g_search = 1;
    g_proven = false;
    g_searchedAt = GetTickCount64();
    std::thread(search).detach();
}

// "" when the cash is AMOUNT now; "searching" while step 1 runs; else why not.
std::string setCash(long long amount) {
    if (getGameVersion() != kBuild) return "setting cash only knows build 1.0.2.1";
    if (amount < 0 || amount > kMost) return "the amount must be 0 to 999,999,999";
    if (!entriesValid()) {
        if (g_search == 1) return "searching";
        if (g_search == 2 && !g_proven) prove();
        if (!entriesValid()) {
            // Nothing to write into: a new search, unless one just ended (then the cheat makes an entry first).
            if (g_search == 2 && GetTickCount64() - g_searchedAt < 15000) {
                if (callCount() == 0 && addStoryCash()) {  // a few frames later there is an entry to find
                    startSearch();
                    return "searching";
                }
                return "no entry of cash found for the player";
            }
            startSearch();
            return "searching";
        }
    }
    std::vector<uint64_t> es;
    {
        std::lock_guard<std::mutex> l(g_lock);
        es = g_entries;
    }
    std::vector<long long> old(es.size());
    for (size_t i = 0; i < es.size(); i++) rd(es[i] + 0x18, old[i]);
    // The first entry (the pocket's) takes the amount, the others what they had as long as it fits.
    long long rest = amount;
    std::vector<long long> want(es.size());
    for (size_t i = es.size(); i-- > 1;) {
        want[i] = std::min(old[i], rest);
        rest -= want[i];
    }
    want[0] = rest;
    for (size_t i = 0; i < es.size(); i++) wr64(es[i] + 0x18, want[i]);
    const long long now = callCount();
    if (now == amount) return "";
    for (size_t i = 0; i < es.size(); i++) wr64(es[i] + 0x18, old[i]);
    lhLog("cash: wrote $%lld, the game counts $%lld: put back", amount, now);
    std::lock_guard<std::mutex> l(g_lock);
    g_entries.clear();
    return "the game did not count the new amount; nothing changed";
}

}  // namespace

LH_API int setStoryCash(long long amount) {
    const std::string e = setCash(amount);
    if (e.empty()) return 1;
    if (e == "searching") return 2;
    lhLog("setStoryCash: %s", e.c_str());
    return 0;
}

// The console's `cash N`: "" done, "searching", or why not.
std::string consoleSetCash(long long amount) { return setCash(amount); }

namespace {

uint32_t playerInventoryId() {
    nativeInit(kPlayerPedId);
    const uint64_t* pedRet = nativeCall();
    if (!pedRet || !pedRet[0]) return 0;
    const uint64_t ped0 = pedRet[0], ped1 = pedRet[1];
    nativeInit(kInventoryOfPed);
    nativePush64(ped0);
    nativePush64(ped1);
    const uint64_t* invRet = nativeCall();
    if (!invRet) return 0;
    const uint32_t inv = static_cast<uint32_t>(invRet[0]);
    return (inv == 0 || inv == 0xFFFFFFFFu) ? 0u : inv;
}

struct InvCashEntry {
    uint64_t entry = 0;
    uint32_t slotHash = 0;
    long long amount = 0;
};

bool isPocketHash(uint32_t slotHash) {
    return slotHash == kPocket || slotHash == kPocketLegacy;
}

bool isBankHash(uint32_t slotHash) {
    return slotHash == kBankChecking || slotHash == kBankSavings || slotHash == kBankBuckMeToast;
}

bool getCharacterRootGuid(uint32_t invId, uint8_t outGuid[16]) {
    if (!invId || !nativeExists(kGetCharacterRootGuid)) return false;
    std::memset(outGuid, 0, 16);
    nativeInit(kGetCharacterRootGuid);
    nativePush64(invId);
    nativePush64(reinterpret_cast<uint64_t>(outGuid));
    nativeCall();
    uint64_t lo = 0, hi = 0;
    std::memcpy(&lo, outGuid, 8);
    std::memcpy(&hi, outGuid + 8, 8);
    return lo != 0 && hi != 0;
}

uint64_t findInventoryByIdSEH(uint8_t* base, uint32_t invId) {
    __try {
        uint64_t invMgr = 0;
        if (!rd(reinterpret_cast<uint64_t>(base + kRvaInvMgrPtr), invMgr) || !readable(invMgr, 0x7800)) return 0;
        // Swiss-table at invMgr+0x77C8 (numGroups, +0x77D0 groupsPtr, stride 0x110).
        uint32_t numGroups = 0;
        uint64_t groupsPtr = 0;
        if (rd(invMgr + 0x77C8, numGroups) && rd(invMgr + 0x77D0, groupsPtr) &&
            numGroups > 0 && (numGroups & (numGroups - 1)) == 0 && numGroups <= 4096u &&
            readable(groupsPtr, static_cast<size_t>(numGroups) * 0x110u)) {
            for (uint32_t g = 0; g < numGroups; ++g) {
                const uint64_t grp = groupsPtr + static_cast<uint64_t>(g) * 0x110ull;
                uint8_t ctrl[16] = {};
                if (!rd(grp, ctrl)) continue;
                for (int s = 0; s < 16; ++s) {
                    if ((ctrl[s] & 0x80u) != 0u) continue;
                    const uint64_t slotAddr = grp + 0x10ull + static_cast<uint64_t>(s) * 0x10ull;
                    uint32_t k = 0;
                    uint64_t inv = 0;
                    if (rd(slotAddr, k) && k == invId && rd(slotAddr + 8, inv) && readable(inv, 0x90)) return inv;
                }
            }
        }
        using GetInvFn = void* (*)(void*, uint32_t);
        void* inv = reinterpret_cast<GetInvFn>(base + kRvaInvGetById)(reinterpret_cast<void*>(invMgr), invId);
        const uint64_t addr = reinterpret_cast<uint64_t>(inv);
        return readable(addr, 0x90) ? addr : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

size_t collectInvCashEntriesRawSEH(uint8_t* base, uint32_t invId, InvCashEntry* out, size_t maxOut) {
    if (!base || !invId || !out || maxOut == 0) return 0;
    size_t count = 0;
    __try {
        const uint64_t inv = findInventoryByIdSEH(base, invId);
        if (!inv) return 0;
        uint32_t rawGroups = 0;
        uint64_t groupsPtr = 0;
        if (!rd(inv + 0x60, rawGroups) || !rd(inv + 0x68, groupsPtr)) return 0;
        const uint32_t numGroups = rawGroups & 0x0FFFFFFFu;
        if (numGroups == 0 || (numGroups & (numGroups - 1)) != 0 || numGroups > 4096u) return 0;
        if (!readable(groupsPtr, static_cast<size_t>(numGroups) * 0x190u)) return 0;

        for (uint32_t g = 0; g < numGroups && count < maxOut; ++g) {
            const uint64_t grp = groupsPtr + static_cast<uint64_t>(g) * 0x190ull;
            uint8_t ctrl[16] = {};
            if (!rd(grp, ctrl)) continue;
            for (int s = 0; s < 16 && count < maxOut; ++s) {
                if ((ctrl[s] & 0x80u) != 0u) continue;
                const uint64_t entryPtrAddr = grp + 0x10ull + static_cast<uint64_t>(s) * 24ull + 0x10ull;
                uint64_t entry = 0;
                if (!rd(entryPtrAddr, entry) || !entry || !isCashEntry(entry)) continue;
                uint32_t slotHash = 0;
                long long amt = 0;
                if (!rd(entry + 0x40, slotHash) || !rd(entry + 0x18, amt)) continue;
                out[count++] = InvCashEntry{entry, slotHash, amt};
            }
        }
        return count;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

void collectInvCashEntriesSEH(uint8_t* base, uint32_t invId, std::vector<InvCashEntry>& out) {
    InvCashEntry buf[64]{};
    const size_t n = collectInvCashEntriesRawSEH(base, invId, buf, 64);
    out.assign(buf, buf + n);
}

void logCashEntriesOnce(uint32_t invId, const std::vector<InvCashEntry>& entries, long long nativeTotal) {
    static uint32_t s_lastInv = 0;
    static size_t s_lastCount = static_cast<size_t>(-1);
    if (invId == s_lastInv && entries.size() == s_lastCount) return;
    s_lastInv = invId;
    s_lastCount = entries.size();
    std::string summary;
    for (size_t i = 0; i < entries.size() && i < 8; ++i) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s0x%08X=$%lld", i ? " " : "", entries[i].slotHash, entries[i].amount);
        summary += buf;
    }
    lhLog("cash: split inv=0x%08X total=$%lld entries=%zu [%s]", invId, nativeTotal, entries.size(), summary.c_str());
}

bool readSlotBalanceNative(uint32_t invId, uint32_t slotHash, long long& outBal) {
    if (!invId || !nativeExists(kGetGuidFromItemId) || !nativeExists(kItemCountWithGuid)) return false;
    alignas(16) uint8_t rootGuid[16] = {};
    const bool hasRoot = getCharacterRootGuid(invId, rootGuid);

    auto queryWithParent = [&](const uint8_t* parentPtr) -> bool {
        alignas(16) uint8_t guid[16] = {};
        nativeInit(kGetGuidFromItemId);
        nativePush64(invId);
        nativePush64(reinterpret_cast<uint64_t>(parentPtr));
        nativePush64(kCashItem);
        nativePush64(slotHash);
        nativePush64(reinterpret_cast<uint64_t>(guid));
        const uint64_t* gr = nativeCall();
        if (!gr || !gr[0]) return false;

        nativeInit(kItemCountWithGuid);
        nativePush64(invId);
        nativePush64(reinterpret_cast<uint64_t>(guid));
        nativePush64(0);
        const uint64_t* cr = nativeCall();
        if (!cr) return false;
        const long long val = static_cast<long long>(cr[0]);
        if (val < 0 || val > 1000000000000ll) return false;
        outBal = val;
        return true;
    };

    if (hasRoot && queryWithParent(rootGuid)) return true;
    return queryWithParent(nullptr);
}

uint64_t callFindEntryFnSEH(uint8_t* base, uint32_t invId, uint32_t slotHash, const uint8_t rootGuid[16]) {
    __try {
        const uint64_t inv = findInventoryByIdSEH(base, invId);
        if (!inv) return 0;
        using FindEntryFn = void* (*)(void*, uint32_t, const void*, uint32_t);
        void* entry = reinterpret_cast<FindEntryFn>(base + kRvaInvFindEntry)(
            reinterpret_cast<void*>(inv), kCashItem, rootGuid, slotHash);
        const uint64_t addr = reinterpret_cast<uint64_t>(entry);
        if (!addr || !isCashEntry(addr)) return 0;
        uint32_t foundSlot = 0;
        if (!rd(addr + 0x40, foundSlot) || foundSlot != slotHash) return 0;
        return addr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

uint64_t findCashEntryDirectSEH(uint8_t* base, uint32_t invId, uint32_t slotHash) {
    std::vector<InvCashEntry> entries;
    collectInvCashEntriesSEH(base, invId, entries);
    for (const auto& e : entries) {
        if (e.slotHash == slotHash) return e.entry;
    }
    if (isPocketHash(slotHash)) {
        for (const auto& e : entries) {
            if (isPocketHash(e.slotHash)) return e.entry;
        }
        // If only one non-bank cash entry exists in player's inventory, treat it as the active pocket slot.
        uint64_t nonBank = 0;
        int nonBankCount = 0;
        for (const auto& e : entries) {
            if (!isBankHash(e.slotHash)) {
                nonBank = e.entry;
                ++nonBankCount;
            }
        }
        if (nonBankCount == 1) return nonBank;
    }

    alignas(16) uint8_t rootGuid[16] = {};
    getCharacterRootGuid(invId, rootGuid);
    return callFindEntryFnSEH(base, invId, slotHash, rootGuid);
}

uint64_t findSlotEntry(uint32_t invId, uint32_t slotHash) {
    if (uint8_t* base = gameBase(); base && getGameVersion() == kBuild) {
        if (uint64_t e = findCashEntryDirectSEH(base, invId, slotHash)) return e;
    }
    std::lock_guard<std::mutex> l(g_lock);
    for (uint64_t e : g_entries) {
        uint32_t slot = 0;
        if (isCashEntry(e) && rd(e + 0x40, slot) && (slot == slotHash || (isPocketHash(slotHash) && isPocketHash(slot))))
            return e;
    }
    return 0;
}

uint64_t lookupUiBindingRootSEH(uint8_t* base, uint32_t keyHash) {
    __try {
        const uint64_t mapAddr = reinterpret_cast<uint64_t>(base + kRvaUiBindingRoots);
        uint32_t numGroups = 0;
        uint64_t groupsPtr = 0;
        if (!rd(mapAddr, numGroups) || !rd(mapAddr + 8, groupsPtr)) return 0;
        if (numGroups == 0 || (numGroups & (numGroups - 1)) != 0 || numGroups > 4096u) return 0;
        if (!readable(groupsPtr, static_cast<size_t>(numGroups) * 0x190u)) return 0;

        uint32_t h = keyHash;
        h ^= h >> 16;
        h *= 0x85EBCA6Bu;
        h ^= h >> 13;
        h *= 0xC2B2AE35u;
        h ^= h >> 16;
        const uint8_t tag = static_cast<uint8_t>(h & 0x7Fu);
        const uint32_t mask = numGroups - 1u;
        uint32_t g = (h >> 7) & mask;
        const uint32_t maxSteps = std::min<uint32_t>(numGroups, 64u);

        for (uint32_t step = 0; step < maxSteps; ++step, g = (g + 1u) & mask) {
            const uint64_t grp = groupsPtr + static_cast<uint64_t>(g) * 0x190ull;
            uint8_t ctrl[16] = {};
            if (!rd(grp, ctrl)) return 0;
            bool sawEmpty = false;
            for (int s = 0; s < 16; ++s) {
                if (ctrl[s] == tag) {
                    const uint64_t slotAddr = grp + 0x10ull + static_cast<uint64_t>(s) * 24ull;
                    uint32_t k = 0;
                    uint64_t val = 0;
                    if (rd(slotAddr, k) && k == keyHash && rd(slotAddr + 8, val)) {
                        if (val >= 0x10008ull && readable(val - 8, 0x20)) return val - 8;
                        return 0;
                    }
                } else if (ctrl[s] == 0x80u) {
                    sawEmpty = true;
                }
            }
            if (sawEmpty) return 0;
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

}  // namespace

LH_API int getStoryCashSplit(long long* outPocket, long long* outBank) {
    if (outPocket) *outPocket = 0;
    if (outBank) *outBank = 0;
    if (getGameVersion() != kBuild) return 0;
    const uint32_t inv = playerInventoryId();
    if (!inv) return 0;
    int mask = 0;
    long long pocket = 0, bank = 0;

    std::vector<InvCashEntry> entries;
    if (uint8_t* base = gameBase()) {
        collectInvCashEntriesSEH(base, inv, entries);
    }
    const long long nativeTotal = callCount();
    logCashEntriesOnce(inv, entries, nativeTotal);

    if (readSlotBalanceNative(inv, kPocket, pocket) || readSlotBalanceNative(inv, kPocketLegacy, pocket)) {
        mask |= 1;
    }
    if (readSlotBalanceNative(inv, kBankChecking, bank)) {
        mask |= 2;
    }

    if (mask != 3 && !entries.empty()) {
        long long directPocket = 0, directBank = 0, directOther = 0;
        bool hasP = false, hasB = false;
        int otherCount = 0;
        for (const auto& e : entries) {
            if (isPocketHash(e.slotHash)) {
                directPocket += e.amount;
                hasP = true;
            } else if (isBankHash(e.slotHash)) {
                directBank += e.amount;
                hasB = true;
            } else {
                directOther += e.amount;
                ++otherCount;
            }
        }
        if (!(mask & 1)) {
            if (hasP) {
                pocket = directPocket;
                mask |= 1;
            } else if (otherCount > 0 && !hasB && nativeTotal == directOther) {
                pocket = directOther;
                mask |= 1;
            } else if (otherCount == 1) {
                pocket = directOther;
                mask |= 1;
            }
        }
        if (!(mask & 2) && hasB) {
            bank = directBank;
            mask |= 2;
        }
    }

    if (!(mask & 1) && nativeTotal > bank) {
        pocket = nativeTotal - bank;
        mask |= 1;
    }

    if (outPocket && (mask & 1)) *outPocket = pocket;
    if (outBank && (mask & 2)) *outBank = bank;
    return mask;
}

LH_API int setStoryCashSlot(uint32_t slotHash, long long amount) {
    if (getGameVersion() != kBuild) return 0;
    if (!isPocketHash(slotHash) && !isBankHash(slotHash)) return 0;
    if (amount < 0 || amount > kMost) return 0;
    const uint32_t inv = playerInventoryId();
    if (!inv) return 0;

    uint64_t entry = findSlotEntry(inv, slotHash);
    if (!entry) {
        if (g_search == 1) return 2;
        if (g_search == 2 && !g_proven) prove();
        entry = findSlotEntry(inv, slotHash);
        if (!entry) {
            if (g_search == 2 && GetTickCount64() - g_searchedAt < 15000) return -1;
            startSearch();
            return 2;
        }
    }
    uint32_t actualSlot = slotHash;
    rd(entry + 0x40, actualSlot);

    long long oldMem = 0;
    if (!rd(entry + 0x18, oldMem)) return 0;
    const long long oldTotal = callCount();
    if (!wr64(entry + 0x18, amount)) return 0;

    long long verify = 0;
    if (readSlotBalanceNative(inv, actualSlot, verify) && verify == amount) return 1;
    const long long newTotal = callCount();
    const long long expectedDelta = amount - oldMem;
    if (newTotal >= 0 && oldTotal >= 0 && (newTotal - oldTotal) == expectedDelta) return 1;
    if (rd(entry + 0x18, verify) && verify == amount) return 1;

    wr64(entry + 0x18, oldMem);
    lhLog("setStoryCashSlot(0x%08X/0x%08X): wrote $%lld, verify failed (tot %lld->%lld); rolled back",
          slotHash, actualSlot, amount, oldTotal, newTotal);
    return 0;
}

LH_API int addStoryCashSlot(uint32_t slotHash, long long delta, long long* outNewBalance) {
    if (getGameVersion() != kBuild) return 0;
    if (!isPocketHash(slotHash) && !isBankHash(slotHash)) return 0;
    const uint32_t inv = playerInventoryId();
    if (!inv) return 0;

    uint64_t entry = findSlotEntry(inv, slotHash);
    long long cur = 0;
    bool haveCur = false;
    if (entry && rd(entry + 0x18, cur) && cur >= 0 && cur <= kMost) {
        haveCur = true;
    } else {
        uint32_t queryHash = slotHash;
        if (isPocketHash(slotHash)) {
            if (readSlotBalanceNative(inv, kPocket, cur) || readSlotBalanceNative(inv, kPocketLegacy, cur))
                haveCur = true;
        } else if (readSlotBalanceNative(inv, queryHash, cur)) {
            haveCur = true;
        }
    }
    if (!haveCur) return -1;

    const long long want = cur + delta;
    if (want < 0 || want > kMost) return 0;
    const int rc = setStoryCashSlot(slotHash, want);
    if (rc == 1 && outNewBalance) *outNewBalance = want;
    return rc;
}

LH_API uint64_t getUiBindingRoot(uint32_t bindingRootHash) {
    if (getGameVersion() != kBuild || !bindingRootHash) return 0;
    uint8_t* base = gameBase();
    if (!base) return 0;
    return lookupUiBindingRootSEH(base, bindingRootHash);
}

LH_API BOOL isUiBindingRootActive(uint32_t bindingRootHash) {
    return getUiBindingRoot(bindingRootHash) != 0 ? TRUE : FALSE;
}

namespace {

constexpr uint64_t kVmHdrMask = 0x00FFFFFFFFFFFFFFull;
constexpr uint32_t kUiHomeHash = 0x5AF9E133u;
constexpr uint32_t kUiPayHash = 0xAFA5C049u;

bool isValidVmRecSEH(uint64_t rec, uint64_t* outProg = nullptr, uint32_t* outIdx = nullptr) {
    if (!rec || (rec & 7) != 0 || !readable(rec, 0x88)) return false;
    uint64_t prog = 0;
    uint32_t idx = 0;
    if (!rd(rec + 0x50, prog) || !prog || !readable(prog, 0x38)) return false;
    if (!rd(rec + 0x1C, idx)) return false;
    uint64_t types = 0;
    if (!rd(prog + 0x30, types) || !types) return false;
    if (types + 0x88ull * idx != rec) return false;
    if (outProg) *outProg = prog;
    if (outIdx) *outIdx = idx;
    return true;
}

bool isValidVmObjSEH(uint64_t obj, uint64_t* outRec = nullptr) {
    if (!obj || (obj & 7) != 0 || !readable(obj, 0x18)) return false;
    uint64_t hdr = 0;
    if (!rd(obj, hdr)) return false;
    const uint64_t rec = hdr & kVmHdrMask;
    if (!isValidVmRecSEH(rec)) return false;
    if (outRec) *outRec = rec;
    return true;
}

uint64_t resolveUiSdsObjectSEH(uint64_t sds, uint32_t expectedHash) {
    __try {
        if (!sds || !readable(sds, 0x4D8)) return 0;
        uint32_t sh = 0, gcHandle = 0;
        if (!rd(sds + 0x4A8, sh) || sh != expectedHash) return 0;
        if (!rd(sds + 0x4C8, gcHandle) || (gcHandle & 0x80000002u) != 0x80000002u) return 0;

        uint8_t* tls = lhGameBlock();
        if (!tls || !readable(reinterpret_cast<uint64_t>(tls) + 0x1470, 8)) return 0;
        uint64_t heap = 0;
        if (!rd(reinterpret_cast<uint64_t>(tls) + 0x1470, heap) || !heap || !readable(heap + 0x1608, 0x40)) return 0;

        uint64_t slotsBase = 0;
        uint32_t stride = 0, cap = 0;
        if (!rd(heap + 0x1610, slotsBase) || !rd(heap + 0x161C, stride) || !rd(heap + 0x1640, cap)) return 0;
        if (!slotsBase || stride < 8 || stride > 64 || cap == 0 || cap > 1048576u) return 0;

        const uint32_t slotIdx = (gcHandle & 0x0FFFFFFFu) >> 4;
        if (slotIdx >= cap) return 0;
        uint64_t raw = 0;
        if (!rd(slotsBase + static_cast<uint64_t>(slotIdx) * stride, raw)) return 0;
        const uint64_t obj = raw & kVmHdrMask;
        return isValidVmObjSEH(obj) ? obj : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

struct UiListProbe {
    uint64_t listObj = 0;
    uint64_t arrObj = 0;
    uint64_t elemRec = 0;
    uint32_t fieldOff = 0;
    uint32_t arrLen = 0;
    int32_t size = 0;
};

bool findVmListInObjSEH(uint64_t obj, int32_t minSize, int32_t maxSize, UiListProbe* out) {
    if (!out) return false;
    *out = UiListProbe{};
    __try {
        if (!isValidVmObjSEH(obj)) return false;
        for (uint32_t off = 0x08; off <= 0x120; off += 8) {
            uint64_t cand = 0;
            if (!rd(obj + off, cand) || !isValidVmObjSEH(cand) || !readable(cand, 0x20)) continue;
            uint64_t arr = 0;
            int32_t sz = 0;
            if (!rd(cand + 0x10, arr) || !rd(cand + 0x18, sz)) continue;
            if (sz < minSize || sz > maxSize || !isValidVmObjSEH(arr) || !readable(arr, 0x30)) continue;
            uint32_t arrLen = 0, elemSz = 0;
            uint64_t elemRec = 0;
            if (!rd(arr + 0x08, arrLen) || !rd(arr + 0x10, elemSz) || !rd(arr + 0x20, elemRec)) continue;
            if (elemSz != 8 || arrLen < static_cast<uint32_t>(sz) || arrLen > 128u || !isValidVmRecSEH(elemRec)) continue;
            uint64_t e0 = 0;
            if (!rd(arr + 0x28, e0) || !isValidVmObjSEH(e0)) continue;
            out->listObj = cand;
            out->arrObj = arr;
            out->elemRec = elemRec;
            out->fieldOff = off;
            out->arrLen = arrLen;
            out->size = sz;
            return true;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = UiListProbe{};
        return false;
    }
}

int32_t findFocusedIndexSEH(uint64_t obj, uint32_t listOff, int32_t appCount) {
    if (!obj || appCount <= 0) return -1;
    __try {
        // Prefer integer slot near the app list or in common binding struct offsets.
        for (uint32_t off = 0x08; off <= 0x120; off += 4) {
            if (off == listOff || off == listOff + 4) continue;
            int32_t val = -1;
            if (rd(obj + off, val) && val >= 0 && val < appCount && val < 32) {
                uint32_t hi = 0;
                if (rd(obj + (off ^ 4), hi) && hi == 0) return val;
            }
        }
        return -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

}  // namespace

LH_API int pollNativePhoneUi(int tryInjectTiles, int tryInjectPayee, const char* /*partnerName*/,
                             int* outFocusedIdx, int* outAppCount, int* outPayeeCount) {
    (void)tryInjectTiles;
    (void)tryInjectPayee;
    if (outFocusedIdx) *outFocusedIdx = -1;
    if (outAppCount) *outAppCount = -1;
    if (outPayeeCount) *outPayeeCount = -1;
    if (getGameVersion() != kBuild) return 0;

    int mask = 0;
    const uint64_t homeSds = getUiBindingRoot(kUiHomeHash);
    const uint64_t paySds = getUiBindingRoot(kUiPayHash);
    const uint64_t homeObj = homeSds ? resolveUiSdsObjectSEH(homeSds, kUiHomeHash) : 0;
    const uint64_t payObj = paySds ? resolveUiSdsObjectSEH(paySds, kUiPayHash) : 0;

    static uint64_t s_lastLoggedHome = 0;
    static uint64_t s_lastLoggedPay = 0;

    if (homeObj) {
        mask |= 1;
        UiListProbe lp{};
        if (findVmListInObjSEH(homeObj, 8, 32, &lp)) {
            if (outAppCount) *outAppCount = lp.size;
            const int32_t foc = findFocusedIndexSEH(homeObj, lp.fieldOff, lp.size);
            if (outFocusedIdx) *outFocusedIdx = foc;
            if (homeObj != s_lastLoggedHome) {
                s_lastLoggedHome = homeObj;
                lhLog("ui: UiHomeScreenApp obj=0x%llX listOff=+0x%X count=%d cap=%u elemRec=0x%llX focused=%d",
                      static_cast<unsigned long long>(homeObj), lp.fieldOff, lp.size, lp.arrLen,
                      static_cast<unsigned long long>(lp.elemRec), foc);
            }
        } else if (homeObj != s_lastLoggedHome) {
            s_lastLoggedHome = homeObj;
            lhLog("ui: UiHomeScreenApp obj=0x%llX (app list layout pending; using in-phone slot grid)",
                  static_cast<unsigned long long>(homeObj));
        }
    }

    if (payObj) {
        mask |= 2;
        UiListProbe pp{};
        if (findVmListInObjSEH(payObj, 1, 32, &pp)) {
            if (outPayeeCount) *outPayeeCount = pp.size;
            if (payObj != s_lastLoggedPay) {
                s_lastLoggedPay = payObj;
                lhLog("ui: UiPaymentApp obj=0x%llX payeesOff=+0x%X count=%d cap=%u elemRec=0x%llX",
                      static_cast<unsigned long long>(payObj), pp.fieldOff, pp.size, pp.arrLen,
                      static_cast<unsigned long long>(pp.elemRec));
            }
        } else if (payObj != s_lastLoggedPay) {
            s_lastLoggedPay = payObj;
            lhLog("ui: UiPaymentApp obj=0x%llX (payees layout pending; using in-phone BuckMe partner sheet)",
                  static_cast<unsigned long long>(payObj));
        }
    }
    return mask;
}
