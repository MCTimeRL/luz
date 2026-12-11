// LuzMenu's game side: runs on its script fiber, the only place that calls natives. Applies the features the card
// wants (as ViceHook's ViceMenu did: held every frame, or every half second where the game's scripts set them back), does the
// actions, and writes the snapshot the card shows.
#pragma once
#include "menu/player.h"

namespace luz::menu {

// What the game side needs from the host besides natives.
struct GameHost {
    void (*wait)(unsigned ms) = nullptr;          // scriptWait
    int (*addStoryCash)() = nullptr;              // LuzHook's addStoryCash, or null
    void (*log)(const char* utf8) = nullptr;
};

// One frame on the script fiber. Natives must be bound (lh::g_native) before; without them it only writes a
// snapshot that says so.
void gameTick(Shared& shared, const GameHost& host);

}  // namespace luz::menu
