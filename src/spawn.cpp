// Spawning objects, vehicles and peds (docs/SPAWNING.md). GTA VI creates entities through async natives that return a
// task. Each call needs the token that the *calling* script program uses for the game's own create task type,
// and the task must be held strongly until it finishes, or the script runtime reclaims it.
// The engine's pin / unpin helpers are found by pattern (patterns.cpp); without them spawning is off.
#define LUZHOOK_BUILDING
#include <windows.h>
#include <intrin.h>

#include <cstring>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

// Task types, as the record hash at +0x10 (the same in every program; the token differs per program).
constexpr uint64_t kObjectTask = 0x5A67CA801EB43EC7ull, kVehicleTask = 0xB160382E3F59FF92ull,
                   kPedTask = 0x50C400F33D4A0D55ull, kGiveTask = 0x8DD851918FCDCCA4ull;
constexpr uint64_t kCreateObject = 0xB5D931480F975EE7ull, kCreateVehicle = 0xE964952958DEF7B3ull,
                   kCreatePed = 0x84FAC91ED5FE7B56ull, kGiveItem = 0xF6B90B9A3B4F8493ull;  // VI_GIVE_ITEM_TO_PED_ASYNC
constexpr int kMaxFrames = 300;

// OV-26b: canonical user-mode range check + SEH __try/__except (no VirtualQuery per page/read).
bool readableRange(uint64_t p, size_t n) {
    return p >= 0x10000ull && n != 0 && p + n > p && p + n <= 0x00007FFFFFFFFFFFull;
}

bool rd(uint64_t p, void* out, size_t n) {
    if (!out || !readableRange(p, n)) return false;
    __try {
        memcpy(out, reinterpret_cast<void*>(p), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool readable(uint64_t p, size_t n) {
    uint8_t a = 0, b = 0;
    return readableRange(p, n) && rd(p, &a, 1) && rd(p + n - 1, &b, 1);
}

}  // namespace

// The game's TLS block for this thread. The layer redirects the game's gs:[0x58] loads to its own TLS slot,
// which is whatever index Windows gave the mapped image: VIctory often gets 16 (+0x80), but 33 was seen too,
// and darner gets its own. So the slot is found: the one whose block has a script context at +0x1478 whose
// vtable and fn[4] lie in the game image and whose fn[4] returns a program with type ranges. Cached; checked
// again whenever the cached slot stops answering.
namespace {
int g_slot = -1;

bool inGame(uint64_t p) {
    uint8_t* base = gameBase();
    if (!base || p < reinterpret_cast<uint64_t>(base)) return false;
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return p < reinterpret_cast<uint64_t>(base) + nt->OptionalHeader.SizeOfImage;
}

uint8_t* blockAt(int slot) {
    uint64_t b = 0;
    return rd(__readgsqword(0x58) + uint64_t(slot) * 8, &b, 8) ? reinterpret_cast<uint8_t*>(b) : nullptr;
}

// The script program the task builder would use, through slot `slot`; 0 if that slot isn't the game's.
uint64_t programVia(int slot) {
    uint8_t* blk = blockAt(slot);
    uint64_t ctx = 0, vt = 0, f4 = 0;
    if (!blk || !rd(reinterpret_cast<uint64_t>(blk) + 0x1478, &ctx, 8) || !ctx || !rd(ctx, &vt, 8) || !inGame(vt) ||
        !rd(vt + 0x20, &f4, 8) || !inGame(f4))
        return 0;
    uint64_t prog = 0;
    __try {
        prog = reinterpret_cast<uint64_t (*)(uint64_t)>(f4)(ctx);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    uint32_t count = 0;
    uint64_t tab = 0;
    if (!prog || !rd(prog + 0x144, &count, 4) || count == 0 || !rd(prog + 0x148, &tab, 8) || !readable(tab, 24))
        return 0;
    return prog;
}
}  // namespace

uint64_t lhScriptProgram() {
    if (g_slot >= 0)
        if (uint64_t p = programVia(g_slot)) return p;
    for (int k = 0; k < 128; ++k)
        if (uint64_t p = programVia(k)) {
            if (k != g_slot) lhLog("the game's TLS slot is %d", k);
            g_slot = k;
            return p;
        }
    return 0;
}

uint8_t* lhGameBlock() {
    if (g_slot < 0) lhScriptProgram();
    return g_slot >= 0 ? blockAt(g_slot) : nullptr;
}

namespace {
uint64_t currentProgram() { return lhScriptProgram(); }

// This program's token for a task type: its type ranges are 24-byte entries {module, ?, first token, end}, at
// program +0x148 (count at +0x144); a module's 136-byte type records are at [module + 0x30].
uint32_t tokenFor(uint64_t typeHash) {
    // One entry per task type (object, vehicle, ped, give): a single entry was thrown out every time the type
    // changed, and each miss reads every type record again.
    static struct { uint64_t program, hash; uint32_t token; } cache[4];
    static unsigned nextEntry;
    uint64_t prog = currentProgram(), tab = 0;
    for (const auto& c : cache)
        if (prog && c.program == prog && c.hash == typeHash) return c.token;
    uint32_t count = 0;
    if (!prog || !rd(prog + 0x148, &tab, 8) || !rd(prog + 0x144, &count, 4)) return 0;
    static uint8_t buf[136 * 4096];
    for (uint32_t i = 0; i < count && i < 64; i++) {
        struct { uint64_t mod, x; uint32_t base, end; } e;
        uint64_t recs = 0;
        if (!rd(tab + i * 24ull, &e, 24) || !rd(e.mod + 0x30, &recs, 8)) continue;
        for (uint32_t first = e.base; first < e.end; first += 4096) {
            uint32_t n = e.end - first < 4096 ? e.end - first : 4096;
            if (!rd(recs + (first - e.base) * 136ull, buf, n * 136ull)) break;
            for (uint32_t k = 0; k < n; k++)
                if (*reinterpret_cast<uint64_t*>(buf + k * 136 + 0x10) == typeHash) {
                    cache[nextEntry++ % 4] = {prog, typeHash, first + k};
                    return first + k;
                }
        }
    }
    return 0;
}

// Calls the strong-handle helper P (pin: holder, object; unpin: holder). Only after ready() found both.
DWORD engineCall(EnginePattern p, void* a, void* b) {
    __try {
        reinterpret_cast<void (*)(void*, void*)>(pattern(p).at)(a, b);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode();
    }
}

// Where a strong handle points now (the GC moves objects): [block + 0x1470] -> [+0x1610] + slot * [+0x161C],
// each slot `object | 1 << 56`.
uint64_t resolveStrong(uint32_t handle) {
    __try {
        uint8_t* blk = lhGameBlock();
        if (!blk) return 0;
        auto ctx = *reinterpret_cast<uint8_t**>(blk + 0x1470);
        uint64_t slots = *reinterpret_cast<uint64_t*>(ctx + 0x1610);
        uint32_t stride = *reinterpret_cast<uint32_t*>(ctx + 0x161C);
        uint64_t v = 0;
        if (!rd(slots + ((handle >> 4) & 0xFFFFFF) * static_cast<uint64_t>(stride), &v, 8)) return 0;
        return v & 0x00FFFFFFFFFFFFFFull;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

struct AsyncSpawnSlot {
    bool active = false;
    bool abandoned = false;  // nobody waits for it any more: what it creates is deleted again
    bool gives = false;      // a give has no entity to hand out or delete
    HMODULE owner = nullptr;
    uint32_t id = 0;
    uint64_t holder[4] = {};
    uint64_t startedMs = 0;
    const char* what = "";
};

constexpr size_t kMaxAsyncSpawns = 96;
AsyncSpawnSlot g_asyncSpawns[kMaxAsyncSpawns];
uint32_t g_nextSpawnGen = 1;

void retireSpawnSlot(AsyncSpawnSlot& s, bool unpin) {
    if (unpin) engineCall(P_UNPIN, s.holder, nullptr);
    s = AsyncSpawnSlot{};
}

// True once the task has finished; Q then holds its first 64 bytes.
bool taskDone(const AsyncSpawnSlot& s, uint64_t (&q)[8]) {
    const uint64_t at = resolveStrong(static_cast<uint32_t>(s.holder[0]));
    return at && rd(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5;
}

// A finished task nobody waits for: the entity it created would stand in the world for good.
void discardSpawnSlot(AsyncSpawnSlot& s, const uint64_t (&q)[8]) {
    Entity ent{};
    memcpy(&ent, &q[5], sizeof(Entity));
    const bool made = !s.gives && !q[4] && ent.valid();
    retireSpawnSlot(s, true);
    if (made) lhDiscardEntity(ent);
}

// Calls natives, so never between a create native and the pin of its task.
void sweepAbandonedSpawns() {
    for (AsyncSpawnSlot& s : g_asyncSpawns) {
        if (!s.active || !s.abandoned) continue;
        uint64_t q[8] = {};
        if (taskDone(s, q)) discardSpawnSlot(s, q);
    }
}

// Asked before the create native: with no slot left, its task could not be followed.
bool spawnSlotFree(const char* what) {
    sweepAbandonedSpawns();
    for (const AsyncSpawnSlot& s : g_asyncSpawns)
        if (!s.active) return true;
    lhLog("%s: async spawn table full (%zu active)", what, kMaxAsyncSpawns);
    return false;
}

LhSpawnTask pinAsyncTask(uint64_t task, const char* what, const void* caller, bool gives = false) {
    uint64_t holder[4] = {};
    if (!readable(task, 0x40) || engineCall(P_PIN, holder, reinterpret_cast<void*>(task)) ||
        !static_cast<uint32_t>(holder[0])) {
        lhLog("%s: the create native gave no task it could hold", what);
        return 0;
    }
    for (size_t i = 0; i < kMaxAsyncSpawns; ++i) {
        if (!g_asyncSpawns[i].active) {
            uint32_t gen = g_nextSpawnGen++;
            if (g_nextSpawnGen == 0 || g_nextSpawnGen >= 0x00FFFFFFu) g_nextSpawnGen = 1;
            const uint32_t id = (gen << 8) | static_cast<uint32_t>(i + 1);
            AsyncSpawnSlot& s = g_asyncSpawns[i];
            s.active = true;
            s.abandoned = false;
            s.gives = gives;
            s.owner = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               static_cast<LPCWSTR>(caller), &s.owner);
            s.id = id;
            memcpy(s.holder, holder, sizeof(holder));
            s.startedMs = GetTickCount64();
            s.what = what;
            return id;
        }
    }
    return 0;  // not reached: spawnSlotFree was asked first
}

// Pins the task a create (or give) native returned, waits for it, and takes the entity out of it (out may be null:
// a give has none). Task layout: +0x00 type record, status byte +0x12 (3 running, 5 done), +0x20 error (0 when
// none), +0x28 the 16-byte entity reference.
BOOL finish(uint64_t task, Entity* out, const char* what) {
    if (out) *out = Entity{};
    uint64_t holder[4] = {};
    if (!readable(task, 0x40) || engineCall(P_PIN, holder, reinterpret_cast<void*>(task)) ||
        !static_cast<uint32_t>(holder[0])) {
        lhLog("%s: the create native gave no task it could hold", what);
        return FALSE;
    }
    uint64_t q[8] = {};
    for (int frame = 0; frame < kMaxFrames; frame++) {
        uint64_t at = resolveStrong(static_cast<uint32_t>(holder[0]));
        if (at && rd(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5) {
            engineCall(P_UNPIN, holder, nullptr);  // released only once done: an early release corrupted the heap
            if (q[4]) {
                lhLog("%s: the game refused it (error object at +0x20)", what);
                return FALSE;
            }
            if (!out) return TRUE;
            memcpy(out, &q[5], sizeof(Entity));
            return out->valid();
        }
        scriptWait(0);
    }
    lhLog("%s: not done after %d frames", what, kMaxFrames);
    return FALSE;
}

bool ready(const char* what) {
    std::string off = patternNeed({P_PIN, P_UNPIN});
    if (!off.empty()) lhLog("%s: spawning is %s", what, off.c_str());
    return off.empty();
}

}  // namespace

LH_API LhSpawnTask beginSpawnObject(uint64_t modelKey, Vector3 pos) {
    const char* what = "beginSpawnObject";
    if (!ready(what) || !spawnSlotFree(what)) return 0;
    uint32_t token = tokenFor(kObjectTask);
    if (!token) return lhLog("%s: no object task type in this script program", what), 0;
    uint64_t cells[11] = {modelKey, 0, 0, 0, 1, 0, 0, 0, 0, 0, token};
    memcpy(&cells[1], &pos, 16);
    nativeInit(kCreateObject);
    for (uint64_t c : cells) nativePush64(c);
    uint64_t* r = nativeCall();
    return r ? pinAsyncTask(r[0], what, _ReturnAddress()) : 0;
}

LH_API LhSpawnTask beginSpawnPed(uint64_t modelKey, Vector3 pos, float heading) {
    const char* what = "beginSpawnPed";
    if (!ready(what) || !spawnSlotFree(what)) return 0;
    uint32_t token = tokenFor(kPedTask);
    if (!token) return lhLog("%s: no ped task type in this script program", what), 0;
    uint64_t cells[14] = {modelKey, 0, 0, 0, 1, 0, 1, 0, 0, static_cast<uint32_t>(-15793149), 1, 0, 0, token};
    memcpy(&cells[1], &pos, 16);
    memcpy(&cells[3], &heading, 4);
    nativeInit(kCreatePed);
    for (uint64_t c : cells) nativePush64(c);
    uint64_t* r = nativeCall();
    return r ? pinAsyncTask(r[0], what, _ReturnAddress()) : 0;
}

LH_API LhSpawnTask beginSpawnVehicle(uint64_t modelKey, Vector3 pos, float heading) {
    const char* what = "beginSpawnVehicle";
    if (!ready(what) || !spawnSlotFree(what)) return 0;
    uint32_t token = tokenFor(kVehicleTask);
    if (!token) return lhLog("%s: no vehicle task type in this script program", what), 0;
    uint64_t cells[14] = {modelKey, 0, 0, 0xFFFFFFFF00000000ull};
    memcpy(&cells[4], &pos, 12);
    memcpy(&cells[6], &heading, 4);
    cells[7] = 0x10100, cells[10] = 0xBF80000000000000ull, cells[13] = token;
    nativeInit(kCreateVehicle);
    for (uint64_t c : cells) nativePush64(c);
    uint64_t* r = nativeCall();
    return r ? pinAsyncTask(r[0], what, _ReturnAddress()) : 0;
}

LH_API int pollSpawn(LhSpawnTask task, Entity* out) {
    sweepAbandonedSpawns();
    if (out) *out = Entity{};
    if (task == 0) return -1;
    const uint32_t idx = (task & 0xFFu);
    if (idx == 0 || idx > kMaxAsyncSpawns) return -1;
    AsyncSpawnSlot& s = g_asyncSpawns[idx - 1];
    if (!s.active || s.abandoned || s.id != task) return -1;

    uint64_t q[8] = {};
    if (taskDone(s, q)) {
        const bool refused = (q[4] != 0);
        const bool gives = s.gives;
        Entity ent{};
        memcpy(&ent, &q[5], sizeof(Entity));
        const char* what = s.what;
        retireSpawnSlot(s, true);
        if (refused) {
            lhLog("%s: the game refused it (error object at +0x20)", what);
            return -1;
        }
        if (gives) return 1;
        if (out) *out = ent;
        return ent.valid() ? 1 : -1;
    }
    const uint64_t now = GetTickCount64();
    if (now >= s.startedMs && (now - s.startedMs) > 6000) {
        lhLog("%s: async task timed out after 6000 ms", s.what);
        s.abandoned = true;  // keep pinned until engine marks status == 5
        return -1;
    }
    return 0;
}

LH_API void cancelSpawn(LhSpawnTask task) {
    sweepAbandonedSpawns();
    if (task == 0) return;
    const uint32_t idx = (task & 0xFFu);
    if (idx == 0 || idx > kMaxAsyncSpawns) return;
    AsyncSpawnSlot& s = g_asyncSpawns[idx - 1];
    if (!s.active || s.abandoned || s.id != task) return;
    uint64_t q[8] = {};
    if (taskDone(s, q))
        discardSpawnSlot(s, q);
    else
        s.abandoned = true;
}

// A plugin was unloaded: what it still had on the way goes too. Deleted by a later sweep, on the script thread.
void lhSpawnAbandonOf(HMODULE module) {
    for (AsyncSpawnSlot& s : g_asyncSpawns)
        if (s.active && s.owner == module) s.abandoned = true;
}

LH_API BOOL spawnObject(uint64_t modelKey, Vector3 pos, Object* out) {
    const char* what = "spawnObject";
    if (!out || !ready(what)) return FALSE;
    sweepAbandonedSpawns();
    uint32_t token = tokenFor(kObjectTask);
    if (!token) return lhLog("%s: no object task type in this script program", what), FALSE;
    // the game's own calls: model, position, false, true, (unread), false, false, 0, cancel token, type token
    uint64_t cells[11] = {modelKey, 0, 0, 0, 1, 0, 0, 0, 0, 0, token};
    memcpy(&cells[1], &pos, 16);
    nativeInit(kCreateObject);
    for (uint64_t c : cells) nativePush64(c);
    return finish(nativeCall()[0], out, what);
}

LH_API BOOL spawnPed(uint64_t modelKey, Vector3 pos, float heading, Ped* out) {
    const char* what = "spawnPed";
    if (!out || !ready(what)) return FALSE;
    sweepAbandonedSpawns();
    uint32_t token = tokenFor(kPedTask);
    if (!token) return lhLog("%s: no ped task type in this script program", what), FALSE;
    // The game's own calls: model, position, heading, true, false, true, (unread), a per-call u64 (0 works),
    // -15793149, true, two cells {0, a managed object} (0, 0 work), type token.
    uint64_t cells[14] = {modelKey, 0, 0, 0, 1, 0, 1, 0, 0, static_cast<uint32_t>(-15793149), 1, 0, 0, token};
    memcpy(&cells[1], &pos, 16);
    memcpy(&cells[3], &heading, 4);
    nativeInit(kCreatePed);
    for (uint64_t c : cells) nativePush64(c);
    return finish(nativeCall()[0], out, what);
}

LH_API BOOL spawnVehicle(uint64_t modelKey, Vector3 pos, float heading, Vehicle* out) {
    const char* what = "spawnVehicle";
    if (!out || !ready(what)) return FALSE;
    sweepAbandonedSpawns();
    uint32_t token = tokenFor(kVehicleTask);
    if (!token) return lhLog("%s: no vehicle task type in this script program", what), FALSE;
    // The 96-byte block as the game's own calls fill it: model at +0x00, -1 at +0x1C, position at +0x20,
    // heading at +0x30, flags 0x10100 at +0x38, -1.0f at +0x54; then the cancel token (0) and the type token.
    uint64_t cells[14] = {modelKey, 0, 0, 0xFFFFFFFF00000000ull};
    memcpy(&cells[4], &pos, 12);
    memcpy(&cells[6], &heading, 4);
    cells[7] = 0x10100, cells[10] = 0xBF80000000000000ull, cells[13] = token;
    nativeInit(kCreateVehicle);
    for (uint64_t c : cells) nativePush64(c);
    return finish(nativeCall()[0], out, what);
}

// Gives one weapon as the game's own cheats do (the RPG cheat, program 0xC3607FD5 f_17caf): VI_GIVE_ITEM_TO_PED_ASYNC
// with the ped (2 cells), a 48-byte request (6 cells), a cancel token (0) and the give task type's token. Request:
// +0x10 the weapon key (joaat of the WEAPONSPEC_* name), +0x18 mode 2 (the ped's usual quantity), +0x1C -1,
// +0x24 the reason joaat("Default"). Found offline (research 2026-12-10: handler 0x4A87F20, check 0x192DA80).
namespace {
uint64_t* callGive(Ped ped, uint32_t weaponKey, const char* what) {
    uint32_t token = tokenFor(kGiveTask);
    if (!token) return lhLog("%s: no give task type in this script program", what), nullptr;
    uint32_t req[12] = {};
    req[4] = weaponKey, req[6] = 2, req[7] = 0xFFFFFFFF, req[9] = 0xE4DF46D5;
    uint64_t cells[10] = {};
    memcpy(&cells[0], &ped, sizeof(Entity));
    memcpy(&cells[2], req, sizeof(req));
    cells[9] = token;
    nativeInit(kGiveItem);
    for (uint64_t c : cells) nativePush64(c);
    return nativeCall();
}
}  // namespace

LH_API LhSpawnTask beginGiveWeapon(Ped ped, uint32_t weaponKey) {
    const char* what = "beginGiveWeapon";
    if (!weaponKey || !ready(what) || !spawnSlotFree(what)) return 0;
    uint64_t* r = callGive(ped, weaponKey, what);
    return r ? pinAsyncTask(r[0], what, _ReturnAddress(), true) : 0;
}

LH_API BOOL giveWeapon(Ped ped, uint32_t weaponKey) {
    const char* what = "giveWeapon";
    if (!weaponKey || !ready(what)) return FALSE;
    sweepAbandonedSpawns();
    uint64_t* r = callGive(ped, weaponKey, what);
    if (!r || !finish(r[0], nullptr, what)) return FALSE;
    lhLog("%s: gave 0x%08X", what, weaponKey);
    return TRUE;
}
