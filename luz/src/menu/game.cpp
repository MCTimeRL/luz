#include "menu/game.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "natives.h"

namespace luz::menu {
namespace {

// What LuzMenu has applied, to act once on a value that changed (and to give the game its own back).
bool g_started;
int g_applied[kFeatureCount];
int g_pinApplied[kLiveCount];
ULONGLONG g_lastSlow;
uint32_t g_loggedHash;
float g_stamina, g_staminaMax;
// The jump: when Space last went down on the ground, whether the player was in the air, kicks still to give.
ULONGLONG g_spaceAt;
bool g_wasInAir;
int g_kicks;

Vector3 vec(float x, float y, float z) { return Vector3{x, y, z, 0}; }
Ped me() { return PLAYER::PLAYER_PED_ID(); }

// Story cash is an inventory item, currency_cash, not a ped value (as ViceHook's ViceMenu read it).
long long cashBalance(Ped p) {
    int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(p);
    return INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, 0x7C407083, TRUE);
}

// A push up and forward: there is no velocity getter, so the direction comes from the heading.
void launch(Entity e, float forward, float up) {
    Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(e);
    ENTITY::SET_ENTITY_VELOCITY(e, vec(f.x * forward, f.y * forward, up));
}

void setVital(Ped p, int i, int permille) {
    const float max = PED::VI_GET_PED_VITAL_MAX(p, i);
    if (max > 0) PED::VI_SET_PED_VITAL(p, max * permille / 1000.f, i);
}

void fillUp(Ped p) {
    ENTITY::SET_ENTITY_HEALTH(p, ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE), Entity{}, FALSE, FALSE);
    PED::_RESTORE_PED_STAMINA(p, 100.f);
    for (int i = 0; i < 6; i++) setVital(p, i, 1000);
}

void setHealth(Ped p, int v) {
    const int max = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
    ENTITY::SET_ENTITY_HEALTH(p, std::clamp(v, 1, max > 0 ? max : v), Entity{}, FALSE, FALSE);
}

void setWanted(Ped p, int stars) {
    PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
    if (stars > 0) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p, stars);
}

void applyVisibility(Ped p, int percent) {
    if (percent <= 0) {
        ENTITY::SET_ENTITY_VISIBLE(p, FALSE);
        return;
    }
    ENTITY::SET_ENTITY_VISIBLE(p, TRUE);
    if (percent >= 100) ENTITY::RESET_ENTITY_ALPHA(p);
    else ENTITY::SET_ENTITY_ALPHA(p, percent * 255 / 100, FALSE);
}

// Maximum health at PERCENT of the game's own, which is noted the first time it is changed.
int g_baseMaxHealth;
void applyMaxHealth(Ped p, int percent) {
    if (!g_baseMaxHealth) g_baseMaxHealth = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
    if (g_baseMaxHealth <= 0) return;
    const int want = g_baseMaxHealth * percent / 100;
    if (ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE) != want) PED::SET_PED_MAX_HEALTH(p, want);
}

void applyIgnore(Ped p, int who) {
    PLAYER::SET_POLICE_IGNORE_PLAYER(p, who >= 1 ? TRUE : FALSE);
    PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, who >= 2 ? TRUE : FALSE);
}

// A value that changed: what it does once (the game's own value back when it went back to the game's).
void applyFeature(int f, int v, Ped p) {
    switch (f) {
    case kGod:
        ENTITY::SET_ENTITY_INVINCIBLE(p, v ? TRUE : FALSE);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(p, v ? FALSE : TRUE);
        break;
    case kRagdoll: PED::SET_PED_CAN_RAGDOLL(p, v ? FALSE : TRUE); break;
    case kIgnore: applyIgnore(p, v); break;
    case kVisibility: applyVisibility(p, v); break;
    case kRunRate:
        if (v == 100) PED::SET_PED_MOVE_RATE_OVERRIDE(p, 1.0f);
        break;
    case kMaxWanted: PLAYER::SET_MAX_WANTED_LEVEL(v); break;
    case kMaxHealth: applyMaxHealth(p, v); break;
    case kRegen: PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(PLAYER::GET_PLAYER_INDEX(), v / 10.f); break;
    case kStaminaUse: PED::_SET_STAMINA_DEPLETION_MULTIPLIER(p, v / 100.f); break;
    case kWantedRate:
        if (v == 100) PLAYER::RESET_WANTED_LEVEL_DIFFICULTY(p);
        else PLAYER::SET_WANTED_LEVEL_DIFFICULTY(p, v / 100.f);
        break;
    default: break;
    }
}

// Where the player was a frame ago, to tell how fast it moves (there is no velocity getter).
struct Motion {
    Vector3 pos{};
    ULONGLONG at = 0;
    bool known = false;
};
Motion g_motion;

// Gliding: a fall faster than CAP m/s is held at CAP, the sideways speed kept.
void glide(Ped p, float cap, const Vector3& v) {
    if (!ENTITY::IS_ENTITY_IN_AIR(p) || PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) return;
    if (v.z < -cap) ENTITY::SET_ENTITY_VELOCITY(p, vec(v.x, v.y, -cap));
}

// Swimming FACTOR (Rate10) times as fast: while the player wants to move, a push along where it faces, at the
// game's swim speed for that move (about 0.9 m/s per step of walk, run, sprint) times FACTOR.
void swim(Ped p, int factor) {
    if (!PED::IS_PED_SWIMMING(p)) return;
    const float blend = TASK::GET_PED_DESIRED_MOVE_BLEND_RATIO(p);
    if (blend < 0.1f) return;
    const float speed = 0.9f * blend * factor / 10.f;
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(p);
    ENTITY::SET_ENTITY_VELOCITY(p, vec(f.x * speed, f.y * speed, f.z * speed));
}

// A pin that changed. Unpinning the wanted level gives the game its wanted level back.
void applyPin(int l, int was, int now, Ped p, const int* want) {
    if (l != kWanted) return;
    if (was == 0) PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
    if (now == kUnpinned) PLAYER::SET_MAX_WANTED_LEVEL(want[kMaxWanted]);
    else if (now > 0) setWanted(p, now);
}

void doAction(const Action& a, Ped p, Shared& shared, const GameHost& host) {
    switch (a.act) {
    case Act::Heal: {
        const int before = ENTITY::GET_ENTITY_HEALTH(p);
        fillUp(p);
        shared.addResult({"Healed", true, before, ENTITY::GET_ENTITY_HEALTH(p)});
        break;
    }
    case Act::Launch: launch(p, 0.f, 25.f); break;
    case Act::Clean:
        PED::CLEAR_PED_BLOOD_DAMAGE(p);
        PED::CLEAR_PED_ENV_DIRT(p);
        PED::CLEAR_PED_WETNESS(p);
        shared.addResult({"Cleaned up"});
        break;
    case Act::SetLive:
        if (a.arg == kHealth) setHealth(p, a.value);
        else if (a.arg == kWanted) setWanted(p, a.value);
        else if (a.arg >= kVital0 && a.arg < kLiveCount) setVital(p, a.arg - kVital0, a.value);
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

// The jump, REACH (Rate10) times as high: a jump starts when the player leaves the ground and either the game says
// it is a jump (IS_PED_JUMPING, which under larp never reads true) or Space went down just before. Then three kicks
// up, one a frame: the jump's own movement overwrites a single one now and then.
void jump(Ped p, int reach) {
    const ULONGLONG now = GetTickCount64();
    const bool inAir = ENTITY::IS_ENTITY_IN_AIR(p) != FALSE;
    if (!inAir && (GetAsyncKeyState(VK_SPACE) & 0x8000)) g_spaceAt = now;
    if (inAir && !g_wasInAir && !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) &&
        (PED::IS_PED_JUMPING(p) || now - g_spaceAt < 400))
        g_kicks = 3;
    g_wasInAir = inAir;
    if (g_kicks > 0) {
        g_kicks--;
        const float up = jumpPush(reach);
        launch(p, 2.5f + 0.35f * up, up);
    }
}

}  // namespace

void gameTick(Shared& shared, const GameHost& host) {
    Snapshot s;
    s.hasCashCheat = host.addStoryCash != nullptr;
    if (!g_started) {
        g_started = true;
        for (int f = 0; f < kFeatureCount; f++) g_applied[f] = kFeatureRange[f].game;
        for (int& v : g_pinApplied) v = kUnpinned;
    }
    if (!lh::g_native.ready()) {
        shared.takeActions();
        shared.setSnapshot(s);
        return;
    }
    s.hasNatives = true;
    Ped p = me();
    if (!p.valid()) {
        g_motion.known = false;
        shared.setSnapshot(s);  // actions wait for the player
        return;
    }
    s.inWorld = true;

    // Values and pins changed since the last frame.
    int want[kFeatureCount], pinned[kLiveCount];
    for (int f = 0; f < kFeatureCount; f++) {
        want[f] = shared.want[f].load();
        if (want[f] == g_applied[f]) continue;
        applyFeature(f, want[f], p);
        g_applied[f] = want[f];
    }
    for (int l = 0; l < kLiveCount; l++) {
        pinned[l] = shared.pinned[l].load();
        if (pinned[l] == g_pinApplied[l]) continue;
        applyPin(l, g_pinApplied[l], pinned[l], p, want);
        g_pinApplied[l] = pinned[l];
    }
    for (const Action& a : shared.takeActions()) doAction(a, p, shared, host);

    // Every frame. How fast the player moves, from where it was a frame ago.
    const ULONGLONG tickNow = GetTickCount64();
    const Vector3 pos = ENTITY::GET_ENTITY_COORDS(p, FALSE);
    Vector3 vel{};
    const bool velKnown = g_motion.known && tickNow > g_motion.at && tickNow - g_motion.at < 200;
    const float elapsed = velKnown ? (tickNow - g_motion.at) / 1000.f : 0;
    if (velKnown) {
        const float dt = elapsed;
        vel = vec((pos.x - g_motion.pos.x) / dt, (pos.y - g_motion.pos.y) / dt, (pos.z - g_motion.pos.z) / dt);
    }
    g_motion = {pos, tickNow, true};
    // Filter motion by elapsed time. Discard discontinuities such as teleports and loading screens.
    static float s_speed = -1;
    static double distance = 0;
    static bool driving = false;
    s.inVehicle = PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE);
    if (!velKnown || driving != s.inVehicle) {
        distance = 0;
        s_speed = -1;
    } else {
        const float v = std::sqrt(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
        if (std::isfinite(v) && v < 200) {
            if (v > 0.3f) distance += v * static_cast<double>(elapsed);
            const float blend = 1.f - std::exp(-elapsed / 0.13f);
            s_speed = s_speed < 0 ? v : s_speed + (v - s_speed) * blend;
        } else s_speed = -1;
    }
    driving = s.inVehicle;
    s.tripMetres = distance;
    // The game's frame rate: its frame counter over the clock, every half second.
    static ULONGLONG s_fpsAt;
    static int s_fpsFrames;
    static float s_fps;
    const int frames = MISC::GET_FRAME_COUNT();
    if (!s_fpsAt || frames < s_fpsFrames) {
        s_fpsAt = tickNow;
        s_fpsFrames = frames;
    } else if (tickNow - s_fpsAt >= 500) {
        s_fps = (frames - s_fpsFrames) * 1000.f / static_cast<float>(tickNow - s_fpsAt);
        s_fpsAt = tickNow;
        s_fpsFrames = frames;
    }
    s.posKnown = true;
    s.x = pos.x;
    s.y = pos.y;
    s.z = pos.z;
    s.heading = ENTITY::GET_ENTITY_HEADING(p);
    s.speed = s_speed;
    s.fps = s_fps > 0 && s_fps < 1000 ? s_fps : 0;
    if (want[kRunRate] != 100) PED::SET_PED_MOVE_RATE_OVERRIDE(p, want[kRunRate] / 100.f);
    if (want[kJump] > 10) jump(p, want[kJump]);
    if (want[kGlide] > 0 && velKnown) glide(p, glideCap(want[kGlide]), vel);
    if (want[kSwim] != 10) swim(p, want[kSwim]);
    if (pinned[kHealth] != kUnpinned && ENTITY::GET_ENTITY_HEALTH(p) != pinned[kHealth]) setHealth(p, pinned[kHealth]);
    if (pinned[kWanted] == 0) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
    }
    // Every half second: the game's scripts set these back now and then.
    const ULONGLONG now = GetTickCount64();
    if (now - g_lastSlow >= 500) {
        g_lastSlow = now;
        if (want[kGod]) {
            ENTITY::SET_ENTITY_INVINCIBLE(p, TRUE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(p, FALSE);
        }
        if (want[kRagdoll]) PED::SET_PED_CAN_RAGDOLL(p, FALSE);
        if (want[kIgnore]) applyIgnore(p, want[kIgnore]);
        if (want[kVisibility] != 100) applyVisibility(p, want[kVisibility]);
        if (want[kMaxHealth] != 100) applyMaxHealth(p, want[kMaxHealth]);
        if (want[kRegen] != 10) PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(PLAYER::GET_PLAYER_INDEX(), want[kRegen] / 10.f);
        if (want[kStaminaUse] != 100) PED::_SET_STAMINA_DEPLETION_MULTIPLIER(p, want[kStaminaUse] / 100.f);
        if (want[kWantedRate] != 100) PLAYER::SET_WANTED_LEVEL_DIFFICULTY(p, want[kWantedRate] / 100.f);
        if (pinned[kWanted] == 0) {
            PLAYER::SET_MAX_WANTED_LEVEL(0);
        } else if (pinned[kWanted] > 0) {
            if (PLAYER::GET_MAX_WANTED_LEVEL() < pinned[kWanted]) PLAYER::SET_MAX_WANTED_LEVEL(pinned[kWanted]);
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(p) != pinned[kWanted]) setWanted(p, pinned[kWanted]);
        } else if (want[kMaxWanted] != 5 && PLAYER::GET_MAX_WANTED_LEVEL() != want[kMaxWanted]) {
            PLAYER::SET_MAX_WANTED_LEVEL(want[kMaxWanted]);
        }
        if (pinned[kStamina] != kUnpinned) PED::_RESTORE_PED_STAMINA(p, 100.f);
        for (int i = 0; i < 6; i++)
            if (pinned[kVital0 + i] != kUnpinned) setVital(p, i, pinned[kVital0 + i]);
        // Stamina by its third-party names: read twice a second, not every frame.
        g_stamina = PED::_GET_PED_STAMINA(p);
        g_staminaMax = PED::_GET_PED_MAX_STAMINA(p);
    }

    // What the card shows.
    s.health = static_cast<float>(ENTITY::GET_ENTITY_HEALTH(p));
    s.healthMax = static_cast<float>(ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE));
    s.stamina = g_stamina;
    s.staminaMax = g_staminaMax > 0 && g_staminaMax < 1e6f ? g_staminaMax : 0;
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
    // What the game gives for the vitals and stamina, raw, into LuzHook.log: once a minute while it changes, to learn
    // what they are (the card shows "–" where a maximum is 0).
    static ULONGLONG s_vitalsLogAt;
    static char s_vitalsLast[320];
    if (host.log && now - s_vitalsLogAt >= 60000) {
        char line[320];
        int n = snprintf(line, sizeof(line), "LuzMenu: vitals (value/max)");
        for (int i = 0; i < 8 && n < static_cast<int>(sizeof(line)) - 40; i++)
            n += snprintf(line + n, sizeof(line) - n, " %d:%g/%g", i, PED::VI_GET_PED_VITAL(p, i), PED::VI_GET_PED_VITAL_MAX(p, i));
        snprintf(line + n, sizeof(line) - n, "; stamina %g/%g", g_stamina, g_staminaMax);
        if (strcmp(line, s_vitalsLast) != 0) {
            strcpy_s(s_vitalsLast, line);
            s_vitalsLogAt = now;
            host.log(line);
        }
    }
    shared.setSnapshot(s);
}

}  // namespace luz::menu
