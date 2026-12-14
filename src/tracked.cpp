// Entities a plugin asks LuzHook to clean up (entityTrack): deleted when the plugin is unloaded, so a reload (Insert)
// leaves no puppet or car standing that nobody drives any more. A plugin can't do it itself: DllMain may not call
// natives. Script thread (fibers and the tick) only, so no lock.
#define LUZHOOK_BUILDING
#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

constexpr uint64_t kDoesEntityExist = 0xD1F0E9882BD42914ull, kDeleteEntity = 0x42E65B68B32C7387ull,
                   kSetVisible = 0x37B27ED0E86B4B03ull, kSetCollision = 0xF6BAC47309907DF6ull,
                   kNoLongerNeeded = 0xE9D4698BB68E2D07ull, kSetCoords = 0xF9F5FD94F97BC258ull;

struct Tracked {
    HMODULE module;
    Entity entity;
};
std::vector<Tracked> g_tracked;

HMODULE moduleAt(const void* address) {
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       static_cast<LPCWSTR>(address), &m);
    return m;
}

void pushEntity(const Entity& e) {
    nativePush64(e.a);
    nativePush64(e.b);
}

bool exists(const Entity& e) {
    nativeInit(kDoesEntityExist);
    pushEntity(e);
    return (nativeCall()[0] & 0xFF) != 0;
}

// DELETE_ENTITY takes a pointer to the reference and deletes only what this script created; anything else is moved
// away, hidden and handed back to the game.
void remove(Entity e) {
    if (!e.valid() || !exists(e)) return;
    Entity copy = e;
    nativeInit(kDeleteEntity);
    nativePush64(reinterpret_cast<uint64_t>(&copy));
    nativeCall();
    if (!exists(e)) return;
    nativeInit(kSetVisible);
    pushEntity(e);
    nativePush64(0);
    nativeCall();
    nativeInit(kSetCollision);
    pushEntity(e);
    nativePush64(0), nativePush64(0), nativePush64(0);
    nativeCall();
    const float away[4] = {0, 0, -500.f, 0};
    uint64_t v[2];
    memcpy(v, away, sizeof(v));
    nativeInit(kSetCoords);
    pushEntity(e);
    nativePush64(v[0]), nativePush64(v[1]);
    for (int i = 0; i < 4; i++) nativePush64(0);
    const float keep = -1.f;
    uint32_t bits;
    memcpy(&bits, &keep, 4);
    nativePush64(bits);
    nativeCall();
    nativeInit(kNoLongerNeeded);
    nativePush64(reinterpret_cast<uint64_t>(&copy));
    nativeCall();
}

}  // namespace

void lhDiscardEntity(Entity e) { remove(e); }

LH_API void entityTrack(Entity e) {
    if (!e.valid()) return;
    HMODULE m = moduleAt(_ReturnAddress());
    for (auto& t : g_tracked)
        if (t.entity == e) {
            t.module = m;
            return;
        }
    g_tracked.push_back({m, e});
}

LH_API void entityUntrack(Entity e) {
    g_tracked.erase(std::remove_if(g_tracked.begin(), g_tracked.end(), [&](const Tracked& t) { return t.entity == e; }),
                    g_tracked.end());
}

size_t entitiesRemoveOf(HMODULE module) {
    size_t n = 0;  // tracked by MODULE; each is deleted, or (a story lead the game keeps) hidden, moved off and released
    for (auto it = g_tracked.begin(); it != g_tracked.end();) {
        if (it->module != module) {
            ++it;
            continue;
        }
        remove(it->entity);
        it = g_tracked.erase(it);
        n++;
    }
    return n;
}
