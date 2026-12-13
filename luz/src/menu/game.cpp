#include "menu/game.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "menu/vehicles.h"
#include "menu/catalog.h"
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

// ---- The vehicle --------------------------------------------------------------------------------------------------

Vehicle g_veh;          // the vehicle the vehicle features were applied to
uint64_t g_vehKey;
int g_vehModel = -1;
bool g_engineOff, g_doorsOpen;
long long g_cashWant = -1;  // an exact amount asked for, while LuzHook still searches
ULONGLONG g_cashAskedAt;

uint64_t modelKey(Entity e) { return lh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e); }

void vehVisibility(Vehicle v, int percent) {
    if (percent <= 0) {
        ENTITY::SET_ENTITY_VISIBLE(v, FALSE);
        return;
    }
    ENTITY::SET_ENTITY_VISIBLE(v, TRUE);
    if (percent >= 100) ENTITY::RESET_ENTITY_ALPHA(v);
    else ENTITY::SET_ENTITY_ALPHA(v, percent * 255 / 100, FALSE);
}

void indestructible(Vehicle v, bool on) {
    ENTITY::SET_ENTITY_INVINCIBLE(v, on ? TRUE : FALSE);
    VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, on ? FALSE : TRUE);
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, on ? FALSE : TRUE);
    VEHICLE::SET_VEHICLE_WHEELS_CAN_BREAK(v, on ? FALSE : TRUE);
    VEHICLE::SET_VEHICLE_ENGINE_CAN_DEGRADE(v, on ? FALSE : TRUE);
    VEHICLE::SET_DISABLE_VEHICLE_PETROL_TANK_DAMAGE(v, on ? TRUE : FALSE);
    VEHICLE::SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE(v, on ? FALSE : TRUE);
}

void repair(Vehicle v) {
    VEHICLE::SET_VEHICLE_FIXED(v);
    VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.f);
    for (int t = 0; t < 8; t++) VEHICLE::SET_VEHICLE_TYRE_FIXED(v, t);
}

// A vehicle feature F at V on vehicle VEH: what it does once (the game's own back when V is the game's).
void applyVehicle(int f, int v, Vehicle veh, Ped p) {
    if (f == kSeatbelt) {  // on you, not on the vehicle
        PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, v ? 1 : 0);
        return;
    }
    if (!veh.valid()) return;
    switch (f) {
    case kVehGod: indestructible(veh, v != 0); break;
    case kVehPower:
        if (v == 10) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, 1.0f);
        break;
    case kVehTop: VEHICLE::MODIFY_VEHICLE_TOP_SPEED(veh, static_cast<float>(v - 100)); break;
    case kVehGrip: VEHICLE::SET_VEHICLE_FRICTION_OVERRIDE(veh, v / 100.f); break;
    case kVehLights: VEHICLE::SET_VEHICLE_LIGHTS(veh, v == 1 ? 3 : v == 2 ? 1 : 0); break;
    case kVehLock: VEHICLE::SET_VEHICLE_DOORS_LOCKED(veh, v ? 2 : 1); break;
    case kVehVisible: vehVisibility(veh, v); break;
    case kVehEngineOn: VEHICLE::SET_VEHICLE_KEEP_ENGINE_ON_WHEN_ABANDONED(veh, v ? TRUE : FALSE); break;
    default: break;
    }
}

// Asks LuzHook for the exact cash; while it is still searching, the next frames ask again.
void askCash(long long amount, Shared& shared, const GameHost& host, Ped p, bool quiet) {
    if (!host.setStoryCash) {
        if (!quiet) shared.addResult({"This LuzHook can't set cash", false});
        return;
    }
    const long long before = cashBalance(p);
    const int r = host.setStoryCash(amount);
    if (r == 2) {
        if (g_cashWant < 0) g_cashAskedAt = GetTickCount64();
        g_cashWant = amount;
        return;
    }
    g_cashWant = -1;
    if (quiet && r == 1) return;
    Result res{r == 1 ? "Cash set" : "Cash could not be set (LuzHook.log says why)", r == 1};
    res.before = before;
    res.after = cashBalance(p);
    shared.addResult(res);
}

// Only the script thread reads the map and moves entities. Never probe unloaded terrain.
struct Trip {
    Entity mover{};
    Ped owner{};
    Location start{}, target{}, previous{};
    ULONGLONG began = 0;
    bool active = false, exact = false;
} trip;

Location mapPoint(const GameHost& host) {
    if (!host.nativeExists || !host.nativeExists(0x3954A11BDFD4E440ull) ||
        !host.nativeExists(0x3C0878C4D64CF2F8ull) || !HUD::IS_WAYPOINT_ACTIVE()) return {};
    const auto p = MAP::_GET_WAYPOINT_COORDS();
    return {p.x,p.y,p.z};
}

void place(Entity e, Location dest) {
    g_motion.known = false;
    ENTITY::SET_ENTITY_VELOCITY(e, vec(0,0,0));
    ENTITY::SET_ENTITY_COORDS(e, vec(dest.x,dest.y,dest.z), FALSE,FALSE,FALSE,FALSE,-1.f);
}

void startTrip(const Action& a, Ped p, Shared& shared, const GameHost& host) {
    if (trip.active) return;
    if (!host.nativeExists) return shared.addResult({"Travel unavailable",false});
    for (auto id : {0xAD4630A3414E9FF6ull,0xF9F5FD94F97BC258ull,0x9D5FCC36F5C8DF0Eull,
                    0x9CE61954D5D63565ull,0x91692E90E3664484ull})
        if (!host.nativeExists(id)) return shared.addResult({"Travel unavailable",false});
    const auto target = a.act == Act::Waypoint ? mapPoint(host) :
                        a.act == Act::ReturnTrip ? trip.previous : a.destination;
    if (!target.valid()) return shared.addResult({a.act == Act::Waypoint ? "Set a waypoint first" : "No destination",false});
    trip.mover = g_veh.valid() ? g_veh : p;
    const auto here = ENTITY::GET_ENTITY_COORDS(trip.mover,FALSE);
    trip.start = {here.x,here.y,here.z};
    if (!trip.start.valid()) return shared.addResult({"Travel unavailable",false});
    trip.target = target;
    trip.owner = p;
    trip.exact = a.act == Act::ReturnTrip || (a.act == Act::Travel && a.arg == 1);
    trip.began = GetTickCount64();
    trip.active = true;
}

void tickTrip(Ped p, Shared& shared) {
    if (!trip.active) return;
    if (trip.owner != p) { trip = {}; return; }
    const auto& d = trip.target;
    const auto elapsed = GetTickCount64() - trip.began;
    if ((g_veh.valid() ? g_veh : p) != trip.mover || elapsed > 9000) {
        if (trip.mover != p && ENTITY::DOES_ENTITY_EXIST(trip.mover)) place(trip.mover,trip.start);
        if (trip.mover == p || g_veh != trip.mover) place(p,trip.start);
        trip.active = false;
        return shared.addResult({"Travel canceled",false});
    }
    STREAMING::REQUEST_COLLISION_AT_COORD(vec(d.x,d.y,d.z));
    if (elapsed >= 350 && ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(trip.mover)) {
        float z = d.z;
        Vector3 normal{};
        const auto current = ENTITY::GET_ENTITY_COORDS(trip.mover,FALSE);
        if (std::abs(current.x-d.x)<5 && std::abs(current.y-d.y)<5 &&
            (trip.exact || MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(vec(d.x,d.y,1000.f),
                            reinterpret_cast<Any>(&z),reinterpret_cast<Any>(&normal))) &&
            std::isfinite(z) && std::abs(z)<5000) {
            place(trip.mover,{d.x,d.y,z+(trip.exact ? 0.f : 1.f)});
            trip.previous = trip.start;
            trip.active = false;
            return shared.addResult({"Arrived"});
        }
    }
    place(trip.mover,{d.x,d.y,std::max(150.f,d.z+50.f)});
}

Session controls;
int baseMinute = 0;

bool has(const GameHost& host, uint64_t id) {
    return host.nativeExists && host.nativeExists(id);
}
void releaseLights(Vehicle v) {
    if ((controls.cabin || controls.hazards) && v.valid() && ENTITY::DOES_ENTITY_EXIST(v)) {
        if (controls.cabin) VEHICLE::SET_VEHICLE_INTERIORLIGHT(v,FALSE);
        if (controls.hazards) for (int side : {0,1}) VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(v,side,FALSE);
    }
    controls.cabin = controls.hazards = false;
}
uint32_t weatherKey(const char* key) {
    uint32_t h = 0;
    for (; *key; ++key) { h += *key; h += h<<10; h ^= h>>6; }
    h += h<<3; h ^= h>>11;
    return h + (h<<15);
}
void readTime(const GameHost& host) {
    if (!has(host,0x3D4E6E6637D30DF7ull) || !has(host,0x47DC2440B1E9DDCEull)) return;
    const int h = CLOCK::GET_CLOCK_HOURS(), m = CLOCK::GET_CLOCK_MINUTES();
    controls.minutes = h>=0 && h<24 && m>=0 && m<60 ? h*60+m : -1;
}
void releaseWeather() {
    if (controls.hold) MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
    if (controls.weather >= 0) {
        MISC::CLEAR_WEATHER_TYPE_PERSIST();
        MISC::_RESET_WEATHER_OVERRIDES();
    }
    controls.hold = false;
    controls.weather = -1;
}
void applyControl(const Action& a, Ped p, Shared& shared, const GameHost& host) {
    auto& w = controls;
    const auto unavailable = [&] { shared.addResult({"Unavailable in this build",false}); };
    const int i = a.value, d = i < 0 ? -1 : 1;
    const auto v = g_veh;
    if ((a.arg >= WashCar || a.arg == Cabin || a.arg == Hazards) && !v.valid())
        return shared.addResult({"Get in a vehicle first",false});
    switch (a.arg) {
    case DayPart: case Hour: case Minute:
        if (w.minutes < 0 || !has(host,0x04D21127C5AD3A60ull)) return unavailable();
        w.minutes = a.arg==DayPart ? nextDayPart(w.minutes,d) : shiftClock(w.minutes, d*(a.arg == Hour ? 60 : 1));
        CLOCK::SET_CLOCK_TIME(w.minutes/60,w.minutes%60,0,FALSE);
        w.scene = -1;
        break;
    case FreezeTime:
        if (!has(host,0x6D40C881B2E5A6F3ull)) return unavailable();
        w.paused = !w.paused;
        CLOCK::PAUSE_CLOCK(w.paused,FALSE);
        break;
    case Pace: {
        if (!has(host,0x9AFE13AD1B3472EDull) || !has(host,0xB7253097FB1124C7ull) ||
            !has(host,0xD20E6BAF34F4CF18ull)) return unavailable();
        if (!baseMinute) {
            int ms = CLOCK::GET_MILLISECONDS_PER_GAME_MINUTE();
            if (ms < 100 || ms > 60000) return unavailable();
            baseMinute = ms;
        }
        w.pace = (w.pace+d+6)%6;
        if (w.pace==2) { CLOCK::_RESET_MILLISECONDS_PER_GAME_MINUTE(); baseMinute=0; }
        else CLOCK::_SET_MILLISECONDS_PER_GAME_MINUTE(baseMinute*100/pacePercent[w.pace]);
        break;
    }
    case FreezeWeather:
        if (!has(host,0x247EEB5028B53208ull)) return unavailable();
        w.hold = !w.hold;
        MISC::_SET_WEATHER_TYPE_FROZEN(w.hold);
        break;
    case Fade: w.fade = (w.fade+d+4)%4; break;
    case ScenePick: case WeatherPick: {
        const bool scene = a.arg == ScenePick;
        if (i<0 || i>=int(scene?std::size(scenes):std::size(climates))) return;
        const int id = scene ? scenes[i].weather : i;
        if (!has(host,0x01F6A4A5A6E8B0E5ull) || !has(host,0xECE1B51627A201A3ull) || !has(host,0x06E9466BDBC31217ull) ||
            (scene && (!has(host,0x04D21127C5AD3A60ull) || !has(host,0x03D84ECC9F9C8B14ull)))) return unavailable();
        w.scene = scene ? i : -1;
        if (!*climates[id].key) { releaseWeather(); break; }
        if (scene) {
            w.minutes = scenes[i].minutes;
            CLOCK::SET_CLOCK_TIME(w.minutes/60,w.minutes%60,0,FALSE);
            w.traffic = scenes[i].traffic;
        }
        if (w.hold) MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
        MISC::SET_WEATHER_TYPE(weatherKey(climates[id].key),TRUE,FALSE,TRUE,w.hold?0.f:float(fadeSeconds[w.fade]),FALSE,FALSE);
        if (w.hold) MISC::_SET_WEATHER_TYPE_FROZEN(TRUE);
        w.weather = id;
        break;
    }
    case Traffic: case Parked: case Crowds: {
        if (!has(host,a.arg==Traffic ? 0x03D84ECC9F9C8B14ull :
                      a.arg==Parked ? 0xC729E2B501205689ull : 0x20E10293D13ADD21ull)) return unavailable();
        int& n = a.arg==Traffic ? w.traffic : a.arg==Parked ? w.parked : w.crowds;
        n = std::clamp(n+d*10,0,100);
        if (a.arg==Traffic) w.scene = -1;
        break;
    }
    case ResetWorld:
        releaseWeather();
        if (w.paused) CLOCK::PAUSE_CLOCK(FALSE,FALSE);
        if (baseMinute) CLOCK::_RESET_MILLISECONDS_PER_GAME_MINUTE();
        baseMinute = 0;
        w.paused = false; w.scene = -1; w.fade = 0; w.pace = 2;
        w.traffic = w.crowds = w.parked = 100;
        break;
    case Refill:
        if (!has(host,0x76405DE098A97F2Full)) return unavailable();
        PED::_RESTORE_PED_STAMINA(p,100.f); break;
    case Sweat:
        if (!has(host,0xEBD9415696ACCF5Cull)) return unavailable();
        PED::_CLEAR_PED_SWEAT(p); break;
    case Laundry:
        if (!has(host,0x93CA7214A2F6FBF2ull)) return unavailable();
        PED::_SET_OUTFIT_DIRT_LEVEL(p,0.f); break;
    case Dry: case Soak: {
        if (!has(host,0xF035151831499B64ull) || !has(host,0x10128FD6A87EE4A5ull)) return unavailable();
        float amount = a.arg == Dry ? 0.f : 1.f;
        if (!amount) PED::CLEAR_PED_WETNESS(p);
        PED::_SET_OUTFIT_WETNESS_LEVEL(p,amount);
        PED::_SET_PED_HAIR_WETNESS(p,amount);
        break;
    }
    case Hazards:
        if (!has(host,0x1561A233A564614Aull)) return unavailable();
        w.hazards = !w.hazards;
        for (int side : {0,1}) VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(v,side,w.hazards);
        break;
    case Cabin:
        if (!has(host,0x0A0EB658A09199B2ull)) return unavailable();
        w.cabin = !w.cabin;
        VEHICLE::SET_VEHICLE_INTERIORLIGHT(v,w.cabin); break;
    case WashCar:
        if (!has(host,0x116EA2F58A73CB9Full)) return unavailable();
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(v,0.f); break;
    case FixEngine:
        if (!has(host,0x74B9AB107423A466ull)) return unavailable();
        VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v,1000.f); break;
    case FixTyres:
        if (!has(host,0xE96DF8FD94B93678ull)) return unavailable();
        for (int t=0;t<8;++t) VEHICLE::SET_VEHICLE_TYRE_FIXED(v,t);
        break;
    case OpenGlass:
        if (!has(host,0x96BAA334B9DDFC73ull)) return unavailable();
        VEHICLE::ROLL_DOWN_WINDOWS(v); break;
    case CloseGlass:
        if (!has(host,0xDA11EA31D6B94BA3ull)) return unavailable();
        for (int j=0;j<4;++j) VEHICLE::ROLL_UP_WINDOW(v,j);
        break;
    case ResetLights: releaseLights(v); break;
    }
}

void doAction(const Action& a, Ped p, Shared& shared, const GameHost& host) {
    switch (a.act) {
    case Act::Waypoint:
    case Act::ReturnTrip:
    case Act::Travel: return startTrip(a,p,shared,host);
    case Act::Control: return applyControl(a,p,shared,host);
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
        if (has(host,0xEBD9415696ACCF5Cull)) PED::_CLEAR_PED_SWEAT(p);
        if (has(host,0x93CA7214A2F6FBF2ull)) PED::_SET_OUTFIT_DIRT_LEVEL(p,0.f);
        if (has(host,0xF035151831499B64ull)) PED::_SET_OUTFIT_WETNESS_LEVEL(p,0.f);
        if (has(host,0x10128FD6A87EE4A5ull)) PED::_SET_PED_HAIR_WETNESS(p,0.f);
        shared.addResult({"Cleaned up"});
        break;
    case Act::SetLive:
        if (a.arg == kHealth) setHealth(p, a.value);
        else if (a.arg == kWanted) setWanted(p, a.value);
        else if (a.arg >= kVital0 && a.arg < kVital0 + 6) setVital(p, a.arg - kVital0, a.value);
        else if (a.arg == kCash) askCash(a.value, shared, host, p, false);
        else if (g_veh.valid() && a.arg == kVehBody) {
            if (a.value >= 1000) VEHICLE::SET_VEHICLE_FIXED(g_veh);
            VEHICLE::SET_VEHICLE_BODY_HEALTH(g_veh, static_cast<float>(a.value));
        } else if (g_veh.valid() && a.arg == kVehEngine) {
            VEHICLE::SET_VEHICLE_ENGINE_HEALTH(g_veh, static_cast<float>(a.value));
        } else if (g_veh.valid() && a.arg == kCruise) {
            VEHICLE::SET_VEHICLE_FORWARD_SPEED(g_veh, a.value / 3.6f, FALSE);
        }
        break;
    case Act::EnterNearest: {
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(p, FALSE);
        Vehicle v = VEHICLE::GET_CLOSEST_VEHICLE(at, 50.f, 0, 70);
        if (!v.valid()) {
            shared.addResult({"No vehicle within 50 m", false});
            break;
        }
        PED::SET_PED_INTO_VEHICLE(p, v, -1);
        shared.addResult({"In the nearest vehicle"});
        break;
    }
    case Act::Spawn: {
        const SpawnModel* m = vehicleAt(a.value);
        if (!m || !host.spawnVehicle) {
            shared.addResult({"This LuzHook can't spawn vehicles", false});
            break;
        }
        const Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, vec(0, 5.f, 0));
        uint64_t cells[2] = {};
        if (!host.spawnVehicle(m->key, at.x, at.y, at.z, ENTITY::GET_ENTITY_HEADING(p), cells)) {
            shared.addResult({"The vehicle did not spawn (LuzHook.log says why)", false});
            break;
        }
        Vehicle v;
        v.a = cells[0];
        v.b = cells[1];
        if (a.arg && v.valid()) PED::SET_PED_INTO_VEHICLE(p, v, -1);
        shared.addResult({"Vehicle spawned"});
        break;
    }
    case Act::Repair: case Act::Flip: case Act::Boost: case Act::VehJump: case Act::Stop: case Act::Engine:
    case Act::Doors: case Act::Explode: case Act::SetLook: case Act::SetPart: {
        Vehicle v = g_veh;
        if (!v.valid()) {
            shared.addResult({"Get in a vehicle first", false});
            break;
        }
        switch (a.act) {
        case Act::Repair: repair(v); shared.addResult({"Vehicle repaired"}); break;
        case Act::Flip: {
            const Vector3 r = ENTITY::GET_ENTITY_ROTATION(v, 2);
            ENTITY::SET_ENTITY_ROTATION(v, vec(0, 0, r.z), 2, TRUE);
            break;
        }
        case Act::Boost: VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, ENTITY::GET_ENTITY_SPEED(v) + 15.f, FALSE); break;
        case Act::VehJump: launch(v, ENTITY::GET_ENTITY_SPEED(v), 9.f); break;
        case Act::Stop: VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, 0.f, FALSE); break;
        case Act::Engine:
            g_engineOff = has(host,0xD33613CFE552CF8Aull) ? VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(v) != FALSE : !g_engineOff;
            VEHICLE::SET_VEHICLE_ENGINE_ON(v, g_engineOff ? FALSE : TRUE, TRUE, g_engineOff ? TRUE : FALSE);
            shared.addResult({g_engineOff ? "Engine off" : "Engine on"});
            break;
        case Act::Doors:
            g_doorsOpen = !g_doorsOpen;
            if (g_doorsOpen)
                for (int d = 0; d < 6; d++) VEHICLE::SET_VEHICLE_DOOR_OPEN(v, d, FALSE, FALSE);
            else
                VEHICLE::SET_VEHICLE_DOORS_SHUT(v, FALSE);
            break;
        case Act::Explode: VEHICLE::EXPLODE_VEHICLE(v, TRUE, FALSE, Entity{}); break;
        case Act::SetLook:
            if (a.arg >= 0 && a.arg < kLookSlots && a.value >= 0 && a.value < kLooks[a.arg].count)
                _UNNAMED::_0xF8D9720AB9633C40(v, static_cast<int>(kLooks[a.arg].ids[a.value]));
            break;
        case Act::SetPart:
            if (a.arg >= 0 && a.arg < kPartSlots && a.value >= 0 && a.value < kPerf[a.arg].count)
                _UNNAMED::_0xF8D9720AB9633C40(v, static_cast<int>(kPerf[a.arg].ids[a.value]));
            break;
        default: break;
        }
        break;
    }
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
    s.hasCashSet = host.setStoryCash != nullptr;
    s.hasSpawn = host.spawnVehicle != nullptr;
    if (!g_started) {
        g_started = true;
        for (int f = 0; f < kFeatureCount; f++) g_applied[f] = kFeatureRange[f].game;
        for (int& v : g_pinApplied) v = kUnpinned;
    }
    struct InventoryScan {
        Ped owner{};
        std::bitset<256> pending, complete;
        size_t cursor = 0;
        ULONGLONG next = 0;
        bool ready = false;
    };
    static InventoryScan scan;
    if (!lh::g_native.ready()) {
        trip = {};
        scan = {};
        shared.takeActions();
        shared.setSnapshot(s);
        return;
    }
    s.hasNatives = true;
    Ped p = me();
    if (!p.valid()) {
        trip = {};
        scan = {};
        g_motion.known = false;
        shared.setSnapshot(s);  // actions wait for the player
        return;
    }
    s.inWorld = true;
    // Query only on the game thread. Publish whole scans so rows never flicker during refresh.
    if (!shared.inventoryVisible.load() || p != scan.owner) scan = {};
    if (shared.inventoryVisible.load() && host.nativeExists && host.nativeExists(0x770BD74372134FD0ull)) {
        s.inventoryAvailable = true;
        scan.owner = p;
        const auto now = GetTickCount64();
        if (now >= scan.next) {
            const auto& entries = catalogEntries();
            for (int i = 0; i < 6 && scan.cursor < entries.size(); ++i, ++scan.cursor)
                scan.pending.set(scan.cursor, WEAPON::HAS_PED_GOT_WEAPON(p, entries[scan.cursor].key, 0, FALSE) != FALSE);
            if (scan.cursor == entries.size()) {
                scan.complete = scan.pending;
                scan.ready = true;
                scan.cursor = 0;
                scan.next = now + 900;
            }
        }
        s.inventoryReady = scan.ready;
        s.owned = scan.complete;
    }

    // Values and pins changed since the last frame.
    int want[kFeatureCount], pinned[kLiveCount];
    for (int f = 0; f < kFeatureCount; f++) {
        want[f] = shared.want[f].load();
        if (f >= kVehFirst || want[f] == g_applied[f]) continue;
        applyFeature(f, want[f], p);
        g_applied[f] = want[f];
    }
    for (int l = 0; l < kLiveCount; l++) {
        pinned[l] = shared.pinned[l].load();
        if (pinned[l] == g_pinApplied[l]) continue;
        applyPin(l, g_pinApplied[l], pinned[l], p, want);
        g_pinApplied[l] = pinned[l];
    }
    // The vehicle: features follow you into the next one, and leave the last one as the game had it.
    {
        Vehicle v = PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(p, FALSE) : Vehicle{};
        if (v != g_veh) {
            releaseLights(g_veh);
            if (g_veh.valid() && ENTITY::DOES_ENTITY_EXIST(g_veh))
                for (int f = kVehFirst; f < kFeatureCount; f++)
                    if (f != kSeatbelt && g_applied[f] != kFeatureRange[f].game) applyVehicle(f, kFeatureRange[f].game, g_veh, p);
            g_veh = v;
            g_vehKey = v.valid() ? modelKey(v) : 0;
            g_vehModel = vehicleOf(g_vehKey);
            g_engineOff = g_doorsOpen = false;
            for (int f = kVehFirst; f < kFeatureCount; f++)
                if (f != kSeatbelt) g_applied[f] = kFeatureRange[f].game;  // a new vehicle starts as the game made it
        }
        for (int f = kVehFirst; f < kFeatureCount; f++) {
            if (want[f] == g_applied[f]) continue;
            if (f != kSeatbelt && !g_veh.valid()) continue;
            applyVehicle(f, want[f], g_veh, p);
            g_applied[f] = want[f];
        }
    }
    if (trip.owner != p) trip = {};
    readTime(host);
    for (const Action& a : shared.takeActions()) doAction(a, p, shared, host);
    if (controls.traffic != 100) {
        VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(controls.traffic/100.f);
        if (has(host,0x6F1E15F3E06E2BBBull))
            VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(controls.traffic/100.f);
    }
    if (controls.parked != 100) VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(controls.parked/100.f);
    if (controls.crowds != 100) {
        PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(controls.crowds/100.f);
        if (has(host,0x5E3FC76785AA9EBCull))
            PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(controls.crowds/100.f);
    }
    s.session = controls;
    if (g_veh.valid() && has(host,0xD33613CFE552CF8Aull))
        s.session.running = VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(g_veh) != FALSE;
    tickTrip(p,shared);
    s.traveling = trip.active;
    s.previous = trip.previous;
    if (shared.mapVisible.load()) s.waypoint = mapPoint(host);
    if (g_cashWant >= 0) {  // still searching
        if (GetTickCount64() - g_cashAskedAt > 30000) {
            g_cashWant = -1;
            shared.addResult({"Cash could not be set (LuzHook.log says why)", false});
        } else {
            askCash(g_cashWant, shared, host, p, false);
        }
    }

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
    s.heading = ENTITY::GET_ENTITY_HEADING(p) * (180.f / 3.14159265f);  // the game's radians (T05), the HUD's degrees
    s.speed = s_speed;
    s.fps = s_fps > 0 && s_fps < 1000 ? s_fps : 0;
    if (want[kRunRate] != 100) PED::SET_PED_MOVE_RATE_OVERRIDE(p, want[kRunRate] / 100.f);
    if (want[kJump] > 10) jump(p, want[kJump]);
    if (want[kGlide] > 0 && velKnown) glide(p, glideCap(want[kGlide]), vel);
    if (want[kSwim] != 10) swim(p, want[kSwim]);
    if (g_veh.valid()) {
        const bool driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(g_veh, -1) == p;
        if (want[kVehPower] != 10) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(g_veh, want[kVehPower] / 10.f);
        // Gravity in the air: the game's pull, less by what is set, as an upward push each frame.
        if (want[kVehGravity] != 100 && velKnown && ENTITY::IS_ENTITY_IN_AIR(g_veh)) {
            const float lift = 9.81f * (1.f - want[kVehGravity] / 100.f) * elapsed;
            ENTITY::SET_ENTITY_VELOCITY(g_veh, vec(vel.x, vel.y, vel.z + lift));
        }
        // Nitro: Shift pushes forward, up to 110 m/s (about 400 km/h).
        if (want[kNitro] && driver && (GetAsyncKeyState(VK_SHIFT) & 0x8000)) {
            const float sp = ENTITY::GET_ENTITY_SPEED(g_veh);
            if (sp < 110.f) VEHICLE::SET_VEHICLE_FORWARD_SPEED(g_veh, sp + 22.f * std::max(elapsed, 0.016f), FALSE);
        }
        // Cruise: the pinned speed held on the road while you neither brake (S, Space) nor fly.
        const int cruise = pinned[kCruise];
        if (cruise > 0 && driver && VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(g_veh) && !(GetAsyncKeyState('S') & 0x8000) &&
            !(GetAsyncKeyState(VK_SPACE) & 0x8000)) {
            const float sp = ENTITY::GET_ENTITY_SPEED(g_veh), target = cruise / 3.6f;
            if (sp < target - 0.3f) VEHICLE::SET_VEHICLE_FORWARD_SPEED(g_veh, std::min(target, sp + 7.f * std::max(elapsed, 0.016f)), FALSE);
        }
    }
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
        if (want[kSeatbelt]) PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, 1);
        if (pinned[kCash] != kUnpinned && g_cashWant < 0 && cashBalance(p) != pinned[kCash]) askCash(pinned[kCash], shared, host, p, true);
        if (g_veh.valid()) {
            Vehicle v = g_veh;
            if (want[kVehGod]) indestructible(v, true);
            const float body = VEHICLE::GET_VEHICLE_BODY_HEALTH(v), engine = VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v);
            if (want[kVehRepair] && (body < 999.f || engine < 999.f)) repair(v);
            if (want[kVehClean]) VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.f);
            if (want[kVehTop] != 100) VEHICLE::MODIFY_VEHICLE_TOP_SPEED(v, static_cast<float>(want[kVehTop] - 100));
            if (want[kVehGrip] != 100) VEHICLE::SET_VEHICLE_FRICTION_OVERRIDE(v, want[kVehGrip] / 100.f);
            if (want[kVehLights]) VEHICLE::SET_VEHICLE_LIGHTS(v, want[kVehLights] == 1 ? 3 : 1);
            if (want[kVehVisible] != 100) vehVisibility(v, want[kVehVisible]);
            if (pinned[kVehBody] != kUnpinned && body < pinned[kVehBody] - 1) {
                if (pinned[kVehBody] >= 1000) VEHICLE::SET_VEHICLE_FIXED(v);
                VEHICLE::SET_VEHICLE_BODY_HEALTH(v, static_cast<float>(pinned[kVehBody]));
            }
            if (pinned[kVehEngine] != kUnpinned && engine < pinned[kVehEngine] - 1)
                VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, static_cast<float>(pinned[kVehEngine]));
        }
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
    if (g_veh.valid()) {
        s.vehicle = true;
        s.vehicleId = static_cast<uint32_t>(g_veh.a ^ (g_veh.a >> 32) ^ g_veh.b);
        s.vehicleModel = g_vehModel;
        s.body = VEHICLE::GET_VEHICLE_BODY_HEALTH(g_veh);
        s.engine = VEHICLE::GET_VEHICLE_ENGINE_HEALTH(g_veh);
        s.upsideDown = ENTITY::IS_ENTITY_UPSIDEDOWN(g_veh) != FALSE;
    }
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
