#include "menu/game.h"

#include <windows.h>

#include <cstdio>

#include "natives.h"

namespace luz::menu {
namespace {

// What LuzMenu has applied, to act on a feature that was switched off (the game's value back) once.
int g_applied[kFeatureCount];
int g_savedMaxWanted = -1;
bool g_jumpBoosted;
ULONGLONG g_lastSlow;
uint32_t g_loggedHash;

Vector3 vec(float x, float y, float z) { return Vector3{x, y, z, 0}; }
Ped me() { return PLAYER::PLAYER_PED_ID(); }

// Story cash is an inventory item, currency_cash, not a ped value (as ViceHook's ViceMenu read it).
long long cashBalance(Ped p) {
    int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(p);
    return INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, 0x7C407083, TRUE);
}

// A push up (and forward): there is no velocity getter, so the direction comes from the heading.
void launch(Entity e, float forward, float up) {
    Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(e);
    ENTITY::SET_ENTITY_VELOCITY(e, vec(f.x * forward, f.y * forward, up));
}

void heal(Ped p) {
    ENTITY::SET_ENTITY_HEALTH(p, ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE), Entity{}, FALSE, FALSE);
    for (int i = 0; i < 6; i++) {  // the six per-ped vitals {current, max}
        float max = PED::VI_GET_PED_VITAL_MAX(p, i);
        if (max > 0) PED::VI_SET_PED_VITAL(p, max, i);
    }
}

// A feature switched off: the game's own value back.
void switchOff(int f, Ped p) {
    switch (f) {
    case kGod:
        ENTITY::SET_ENTITY_INVINCIBLE(p, FALSE);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(p, TRUE);
        break;
    case kNoRagdoll: PED::SET_PED_CAN_RAGDOLL(p, TRUE); break;
    case kInvisible: ENTITY::SET_ENTITY_VISIBLE(p, TRUE); break;
    case kNeverWanted:
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
        PLAYER::SET_MAX_WANTED_LEVEL(g_savedMaxWanted > 0 ? g_savedMaxWanted : 5);
        g_savedMaxWanted = -1;
        break;
    case kPoliceIgnore: PLAYER::SET_POLICE_IGNORE_PLAYER(p, FALSE); break;
    case kEveryoneIgnore: PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, FALSE); break;
    case kRun: PED::SET_PED_MOVE_RATE_OVERRIDE(p, 1.0f); break;
    case kFreeze: ENTITY::FREEZE_ENTITY_POSITION(p, FALSE); break;
    default: break;
    }
}

// A feature switched on: what it does once.
void switchOn(int f, Ped p) {
    if (f == kNeverWanted) {
        if (g_savedMaxWanted < 0) g_savedMaxWanted = PLAYER::GET_MAX_WANTED_LEVEL();
        PLAYER::SET_MAX_WANTED_LEVEL(0);
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
    }
}

void doAction(const Action& a, Ped p, Shared& shared, const GameHost& host) {
    switch (a.act) {
    case Act::Heal:
        heal(p);
        shared.addResult({"Healed"});
        break;
    case Act::Launch: launch(p, 0.f, 25.f); break;
    case Act::SetWanted:
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
        if (a.arg > 0) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p, a.arg);
        break;
    case Act::BringOther: {
        Ped o = PLAYER::VI_GET_SECONDARY_PLAYER_PED();
        if (!o.valid()) {
            shared.addResult({"The other character is not available", false});
            break;
        }
        ENTITY::SET_ENTITY_COORDS(o, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, vec(0, 2.5f, 0)), FALSE, FALSE,
                                  FALSE, FALSE, -1.0f);
        shared.addResult({"Brought the other character"});
        break;
    }
    case Act::AddCash: {
        if (!host.addStoryCash) {
            shared.addResult({"This LuzHook has no cash cheat", false});
            break;
        }
        const long long before = cashBalance(p);
        if (!host.addStoryCash()) {
            shared.addResult({"The cash cheat did not run (LuzHook.log says why)", false});
            break;
        }
        long long after = before;
        for (int i = 0; i < 40 && after == before; i++) {  // it lands a few frames later
            host.wait(50);
            after = cashBalance(p);
        }
        Result r{after != before ? "Cash added" : "The cash cheat ran, the cash did not change", after != before};
        r.before = before;
        r.after = after;
        shared.addResult(r);
        break;
    }
    }
}

}  // namespace

void gameTick(Shared& shared, const GameHost& host) {
    Snapshot s;
    s.hasCashCheat = host.addStoryCash != nullptr;
    if (!lh::g_native.ready()) {
        shared.takeActions();
        shared.setSnapshot(s);
        return;
    }
    s.hasNatives = true;
    Ped p = me();
    if (!p.valid()) {
        shared.setSnapshot(s);  // actions wait for the player
        return;
    }
    s.inWorld = true;

    // Features switched since the last frame.
    int want[kFeatureCount];
    for (int f = 0; f < kFeatureCount; f++) {
        want[f] = shared.want[f].load();
        if (want[f] == g_applied[f]) continue;
        if (!want[f]) switchOff(f, p);
        else if (!g_applied[f]) switchOn(f, p);
        g_applied[f] = want[f];
    }
    for (const Action& a : shared.takeActions()) doAction(a, p, shared, host);

    // Every frame.
    if (want[kRun] > 0 && want[kRun] < kRunSteps) PED::SET_PED_MOVE_RATE_OVERRIDE(p, kRunRates[want[kRun] - 1]);
    if (want[kNeverWanted]) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
    }
    if (want[kSuperJump]) {
        bool jumping = PED::IS_PED_JUMPING(p);
        if (jumping && !g_jumpBoosted) launch(p, 8.f, 16.f);
        g_jumpBoosted = jumping;
    }
    // Every half second: the game's scripts set these back now and then.
    ULONGLONG now = GetTickCount64();
    if (now - g_lastSlow >= 500) {
        g_lastSlow = now;
        if (want[kGod]) {
            ENTITY::SET_ENTITY_INVINCIBLE(p, TRUE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(p, FALSE);
        }
        if (want[kNeverWanted]) PLAYER::SET_MAX_WANTED_LEVEL(0);
        if (want[kPoliceIgnore]) PLAYER::SET_POLICE_IGNORE_PLAYER(p, TRUE);
        if (want[kEveryoneIgnore]) PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, TRUE);
        if (want[kNoRagdoll]) PED::SET_PED_CAN_RAGDOLL(p, FALSE);
        if (want[kInvisible]) ENTITY::SET_ENTITY_VISIBLE(p, FALSE);
        if (want[kStamina]) PED::_RESTORE_PED_STAMINA(p, 100.f);
        if (want[kFreeze]) ENTITY::FREEZE_ENTITY_POSITION(p, TRUE);
    }

    // What the card shows.
    s.health = static_cast<float>(ENTITY::GET_ENTITY_HEALTH(p));
    s.healthMax = static_cast<float>(ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE));
    for (int i = 0; i < 6; i++) {
        s.vital[i] = PED::VI_GET_PED_VITAL(p, i);
        s.vitalMax[i] = PED::VI_GET_PED_VITAL_MAX(p, i);
    }
    s.wanted = PLAYER::GET_PLAYER_WANTED_LEVEL(p);
    s.maxWanted = PLAYER::GET_MAX_WANTED_LEVEL();
    s.cash = cashBalance(p);
    s.cashKnown = true;
    s.characterHash = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(PLAYER::GET_PLAYER_INDEX()));
    s.character = characterOf(s.characterHash);
    if (!s.character && s.characterHash != g_loggedHash && host.log) {
        g_loggedHash = s.characterHash;
        char line[96];
        snprintf(line, sizeof(line), "LuzMenu: character hash 0x%08X is not known yet", s.characterHash);
        host.log(line);
    }
    s.otherAvailable = PLAYER::VI_GET_SECONDARY_PLAYER_PED().valid();
    shared.setSnapshot(s);
}

}  // namespace luz::menu
