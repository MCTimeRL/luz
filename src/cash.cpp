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

constexpr uint32_t kCashItem = 0x7C407083;   // currency_cash
constexpr uint32_t kPocket = 0x7B78A969;     // the carried-cash container
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;
constexpr uint64_t kInventoryOfPed = 0x5C09919CEC2DCB5Dull;
constexpr uint64_t kItemCount = 0x0368842118780FA2ull;
constexpr uint32_t kBuild = 1794606036;
constexpr long long kMost = 999999999;

struct Region {
    uint64_t lo, hi;
};

std::mutex g_lock;
std::vector<uint64_t> g_candidates;  // entries the search found (step 1)
std::vector<uint64_t> g_entries;     // the player's (step 2)
std::atomic<int> g_search{0};        // 0 none, 1 running, 2 done
std::atomic<bool> g_proven{false};
ULONGLONG g_searchedAt;

bool readable(uint64_t p, size_t n) {
    MEMORY_BASIC_INFORMATION mi;
    if (p < 0x10000 || p + n < p) return false;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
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
