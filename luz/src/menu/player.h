// LuzMenu's player features as data: what the card wants (written on the render thread), what the script thread
// sees in the game (a snapshot, written every frame), and the one-off actions between them. Nothing here calls the
// game, so it is shared by the plugin, the offline render (tests/menushot.cpp) and the tests.
//
// Every value is whole numbers in its own unit (Unit): a run rate of x1.85 is 185, a jump of x3.5 is 35. The INI
// keeps them as people read them (runRate=1.85), so Luz's sliders can show and change them.
#pragma once
#include "world.h"
#include <algorithm>
#include <atomic>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <mutex>
#include <string>
#include <vector>

namespace luz::menu {

// How a value is counted, shown and typed.
enum class Unit {
    Count,     // 132 (health points, stars)
    Rate100,   // 185 = x1.85
    Rate10,    // 35 = x3.5
    Percent,   // 45 = 45 %
    Permille,  // 730 = 73 % (live values against their maximum)
    Dollars,   // 1250 = $1,250
    Speed,     // km/h, shown in the HUD's unit
};

// A value's room: LO..HI in steps of STEP, GAME the game's own value.
struct Range {
    int lo, hi, step, game;
    Unit unit;
};

// The values the card sets and the script thread holds (each frame, or each half second where the game's scripts
// set them back). The order is LuzMenu.ini's [player].
enum Feature {
    kGod,         // 0 / 1
    kRagdoll,     // 0 as the game does, 1 never
    kIgnore,      // 0 nobody ignores you, 1 the police, 2 everyone
    kVisibility,  // percent; 100 the game's
    kRunRate,     // Rate100; 100 the game's
    kJump,        // Rate10, how many times as high; 10 the game's
    kMaxWanted,   // stars; 5 the game's
    kMaxHealth,   // percent of the game's maximum health
    kRegen,       // Rate10, how fast health comes back by itself; 10 the game's, 0 never
    kStaminaUse,  // percent of the game's stamina use; 0 never tires
    kGlide,       // percent; 0 off, 100 falls no faster than 2 m/s
    kSwim,        // Rate10, swimming speed; 10 the game's
    kWantedRate,  // percent of how fast the police notice crimes; 100 the game's
    // The vehicle you are in (LuzMenu.ini's [vehicle]); each holds for whichever vehicle that is.
    kVehGod,        // 0 / 1: no damage, no visible damage, tyres that don't burst
    kVehRepair,     // 0 / 1: repaired as soon as it takes damage
    kVehClean,      // 0 / 1: never dirty
    kSeatbelt,      // 0 / 1: never thrown off a bike or through the windscreen
    kVehPower,      // Rate10, engine power; 10 the game's
    kVehTop,        // percent of the game's top speed
    kVehGrip,       // percent of the tyres' grip
    kVehGravity,    // percent of the pull down while the vehicle is in the air; 100 the game's
    kNitro,         // 0 / 1: Shift pushes the vehicle forward
    kVehLights,     // 0 as the game does, 1 always on, 2 off
    kVehLock,       // 0 as the game does, 1 locked for everyone else
    kVehVisible,    // percent; 100 the game's
    kVehEngineOn,   // 0 / 1: the engine keeps running when you get out
    kFeatureCount,
    kVehFirst = kVehGod,
};

inline const char* const kFeatureKeys[kFeatureCount] = {
    "god",       "ragdoll", "ignore",     "visibility", "runRate",   "jumpHeight", "maxWanted",
    "maxHealth", "regen",   "staminaUse", "glide",      "swimSpeed", "wantedRate",
    "indestructible", "autoRepair", "alwaysClean", "seatbelt", "power", "topSpeed", "grip", "gravity",
    "nitro", "lights", "locked", "visibility", "keepEngine"};
// The INI's section of a feature.
inline const char* featureSection(int f) { return f >= kVehFirst ? "vehicle." : "player."; }
inline constexpr Range kFeatureRange[kFeatureCount] = {
    {0, 1, 1, 0, Unit::Count},        {0, 1, 1, 0, Unit::Count},        {0, 2, 1, 0, Unit::Count},
    {0, 100, 5, 100, Unit::Percent},  {50, 500, 5, 100, Unit::Rate100}, {10, 100, 1, 10, Unit::Rate10},
    {0, 5, 1, 5, Unit::Count},        {50, 500, 5, 100, Unit::Percent}, {0, 200, 5, 10, Unit::Rate10},
    {0, 300, 5, 100, Unit::Percent},  {0, 100, 5, 0, Unit::Percent},    {10, 50, 1, 10, Unit::Rate10},
    {0, 300, 5, 100, Unit::Percent},
    {0, 1, 1, 0, Unit::Count},        {0, 1, 1, 0, Unit::Count},        {0, 1, 1, 0, Unit::Count},
    {0, 1, 1, 0, Unit::Count},        {10, 100, 5, 10, Unit::Rate10},   {100, 300, 5, 100, Unit::Percent},
    {50, 300, 5, 100, Unit::Percent}, {0, 100, 5, 100, Unit::Percent},  {0, 1, 1, 0, Unit::Count},
    {0, 2, 1, 0, Unit::Count},        {0, 1, 1, 0, Unit::Count},        {0, 100, 5, 100, Unit::Percent},
    {0, 1, 1, 0, Unit::Count},
};

// Gliding at PERCENT: the fastest fall allowed, in m/s (40 at 1 %, a fall barely slowed; 2 at 100 %, a feather).
inline float glideCap(int percent) { return 40.f - 38.f * percent / 100.f; }

// Live values: the game's, shown as they change, set once by the card, or pinned (held where they are). The order is
// LuzMenu.ini's [pin].
// Cash: set to the dollar, pinned it is held. The vehicle's: its body and engine (pinned: kept whole), and cruise:
// the speed, pinned it is held while you drive.
enum Live { kHealth, kStamina, kWanted, kVital0, kCash = kVital0 + 6, kVehBody, kVehEngine, kCruise, kLiveCount };
inline const char* const kLiveKeys[kLiveCount] = {"health", "stamina", "wanted", "vital1", "vital2", "vital3",
                                                  "vital4", "vital5",  "vital6", "cash",   "body",   "engine",
                                                  "cruise"};
inline constexpr long long kCashMost = 999999999;
// Health's HI is the game's maximum, known only from the snapshot (0 here).
inline constexpr Range kLiveRange[kLiveCount] = {
    {1, 0, 1, 0, Unit::Count},       {0, 1000, 10, 1000, Unit::Permille}, {0, 5, 1, 0, Unit::Count},
    {0, 1000, 10, 1000, Unit::Permille}, {0, 1000, 10, 1000, Unit::Permille}, {0, 1000, 10, 1000, Unit::Permille},
    {0, 1000, 10, 1000, Unit::Permille}, {0, 1000, 10, 1000, Unit::Permille}, {0, 1000, 10, 1000, Unit::Permille},
    {0, static_cast<int>(kCashMost), 100, 0, Unit::Dollars}, {0, 1000, 10, 1000, Unit::Permille},
    {0, 1000, 10, 1000, Unit::Permille}, {0, 300, 5, 0, Unit::Speed},
};
inline constexpr int kUnpinned = -1;

// One-off actions, done on the script thread in the next frame.
struct Location {
    float x = 0, y = 0, z = 0;
    bool valid() const {
        return std::abs(x) < 50000 && std::abs(y) < 50000 && std::abs(z) < 5000 && (x || y || z);
    }
};
enum class Act {
    Control,
    Waypoint, ReturnTrip, Travel,
    Heal, Launch, AddCash, BringOther, SetLive, Clean,
    // The vehicle.
    Repair, Flip, Boost, VehJump, Stop, Engine, Doors, EnterNearest, Explode, SetLook, SetPart, Spawn,
};
struct Action {
    Act act;
    int arg = 0;    // SetLive: which (Live); SetLook, SetPart: the slot
    int value = 0;  // SetLive: the value, in its unit; SetLook, SetPart: the part; Spawn: the model (vehicleModel)
    Location destination{};
};

// What the game shows now. Written by the script thread every frame.
struct Snapshot {
    Session session;
    bool traveling = false;
    Location previous{}, waypoint{};
    std::bitset<256> owned;
    bool inventoryAvailable = false, inventoryReady = false;
    bool inWorld = false;         // the player exists (not a loading screen)
    int character = 0;            // 0 not known, 1 Jason, 2 Lucia
    uint32_t characterHash = 0;   // VI_GET_PLAYER_CHARACTER_HASH, raw
    float health = 0, healthMax = 0;
    float stamina = 0, staminaMax = 0;  // staminaMax 0: the game gave no stamina to read
    float vital[6] = {}, vitalMax[6] = {};
    int wanted = 0, maxWanted = 5;
    bool cashKnown = false;
    long long cash = 0;
    bool otherAvailable = false;  // the character you don't play is in the world
    bool hasNatives = false;      // LuzHook gave LuzMenu its native exports
    bool hasCashCheat = false;    // ... and addStoryCash
    bool hasCashSet = false;      // ... and setStoryCash
    bool hasSpawn = false;        // ... and spawnVehicle
    // The vehicle you are in.
    bool vehicle = false;
    uint32_t vehicleId = 0;       // its handle, to tell one vehicle from the next
    int vehicleModel = -1;        // its model in kVehicles (vehicleModel), -1 not in the list
    float body = 0, engine = 0;   // 0..1000 (the engine's can go below 0: burning)
    bool upsideDown = false;
    // For the HUD.
    bool posKnown = false;
    float x = 0, y = 0, z = 0, heading = 0;
    double tripMetres = 0;        // since entering the vehicle or starting on foot
    float speed = -1;             // m/s, smoothed; -1 not known
    bool inVehicle = false;
    float fps = 0;                // the game's frames a second; 0 not known
};

// A live value from the snapshot, in its unit; -1 when the game gave none.
inline int liveValue(const Snapshot& s, int l) {
    auto permille = [](float v, float max) { return max > 0 ? static_cast<int>(std::lround(v * 1000 / max)) : -1; };
    switch (l) {
    case kHealth: return s.healthMax > 0 ? static_cast<int>(std::lround(s.health)) : -1;
    case kStamina: return permille(s.stamina, s.staminaMax);
    case kWanted: return s.wanted;
    case kCash: return s.cashKnown ? static_cast<int>(std::clamp<long long>(s.cash, 0, kCashMost)) : -1;
    case kVehBody: return s.vehicle ? std::clamp(static_cast<int>(std::lround(s.body)), 0, 1000) : -1;
    case kVehEngine: return s.vehicle ? std::clamp(static_cast<int>(std::lround(s.engine)), 0, 1000) : -1;
    case kCruise: return s.vehicle && s.speed >= 0 ? static_cast<int>(std::lround(s.speed * 3.6f)) : -1;
    default: return permille(s.vital[l - kVital0], s.vitalMax[l - kVital0]);
    }
}

// A live value's range now (health's top is the game's maximum).
inline Range liveRange(const Snapshot& s, int l) {
    Range r = kLiveRange[l];
    if (l == kHealth) {
        r.hi = std::max(1, static_cast<int>(std::lround(s.healthMax)));
        r.game = r.hi;
        r.step = std::max(1, r.hi / 100);
    }
    return r;
}

// A result of an action, for the card to show ("Healed", "+$250,000").
struct Result {
    std::string what;  // English; the card translates
    bool ok = true;
    long long before = 0, after = 0;  // AddCash
};

// Between the render thread (the card) and the script thread (the game).
class Shared {
public:
    Shared() {
        for (int f = 0; f < kFeatureCount; f++) want[f] = kFeatureRange[f].game;
        for (auto& p : pinned) p = kUnpinned;
    }
    std::atomic<bool> mapVisible{false};
    std::atomic<bool> inventoryVisible{false};
    std::atomic<int> want[kFeatureCount];
    std::atomic<int> pinned[kLiveCount];  // kUnpinned, or the value held

    void post(Action a) {
        std::lock_guard<std::mutex> l(lock_);
        actions_.push_back(a);
    }
    std::vector<Action> takeActions() {
        std::lock_guard<std::mutex> l(lock_);
        std::vector<Action> out;
        out.swap(actions_);
        return out;
    }
    void setSnapshot(const Snapshot& s) {
        std::lock_guard<std::mutex> l(lock_);
        snap_ = s;
    }
    Snapshot snapshot() const {
        std::lock_guard<std::mutex> l(lock_);
        return snap_;
    }
    void addResult(Result r) {
        std::lock_guard<std::mutex> l(lock_);
        results_.push_back(std::move(r));
    }
    std::vector<Result> takeResults() {
        std::lock_guard<std::mutex> l(lock_);
        std::vector<Result> out;
        out.swap(results_);
        return out;
    }

private:
    mutable std::mutex lock_;
    std::vector<Action> actions_;
    std::vector<Result> results_;
    Snapshot snap_;
};

// ---- Values ------------------------------------------------------------------------------------------------------

inline int clampTo(const Range& r, int v) { return v < r.lo ? r.lo : v > r.hi ? r.hi : v; }

// One press of 4 or 6 (DIR -1 or 1), the REPEATS-th in a row while it is held: steps of 1, then 10, then 100, but
// never more than a tenth of the range at once.
inline int nudge(const Range& r, int v, int dir, int repeats) {
    const int mult = repeats < 6 ? 1 : repeats < 20 ? 10 : 100;
    const int most = std::max(r.step, (r.hi - r.lo) / 10 / r.step * r.step);
    const int step = std::min(r.step * mult, most);
    // From a value off the grid of whole steps (typed, or the game's own), the first step lands on it.
    int next = v + dir * step;
    const int off = ((v % r.step) + r.step) % r.step;
    if (off) next = dir > 0 ? v + (r.step - off) : v - off;
    return clampTo(r, next);
}

// How many of the unit's counts make one of what people type ("1.85" for x1.85 is 185 counts).
inline double unitScale(Unit u) {
    switch (u) {
    case Unit::Rate100: return 100;
    case Unit::Rate10: return 10;
    case Unit::Permille: return 10;
    default: return 1;
    }
}

// What was typed ("1.85", "1,85", "73"), as a value in R; false when it is no number.
inline bool parseTyped(const std::wstring& typed, const Range& r, int& out) {
    std::wstring s;
    for (wchar_t c : typed) {
        if (r.unit == Unit::Dollars && (c == L',' || c == L'.')) continue;  // thousands: 1.250 or 1,250
        s += c == L',' ? L'.' : c;
    }
    if (s.empty() || s == L".") return false;
    wchar_t* end = nullptr;
    const double d = wcstod(s.c_str(), &end);
    if (!end || *end) return false;
    out = clampTo(r, static_cast<int>(std::lround(d * unitScale(r.unit))));
    return true;
}

// A value as the card shows it: "x1.85", "x3.5", "45 %", "73 %", "132".
inline std::wstring formatValue(int v, Unit u, bool german = false) {
    wchar_t b[32];
    switch (u) {
    case Unit::Rate100: swprintf_s(b, L"x%d.%02d", v / 100, v % 100); break;
    case Unit::Rate10: swprintf_s(b, L"x%d.%d", v / 10, v % 10); break;
    case Unit::Percent: swprintf_s(b, L"%d %%", v); break;
    case Unit::Permille: swprintf_s(b, L"%d %%", static_cast<int>(std::lround(v / 10.0))); break;
    case Unit::Speed: swprintf_s(b, L"%d km/h", v); break;
    case Unit::Dollars: {
        std::wstring digits = std::to_wstring(v), out;
        for (size_t i = 0; i < digits.size(); i++) {
            if (i && (digits.size() - i) % 3 == 0) out += german ? L'.' : L',';
            out += digits[i];
        }
        return german ? out + L" $" : L"$" + out;
    }
    default: swprintf_s(b, L"%d", v); break;
    }
    std::wstring s = b;
    if (german)
        for (auto& c : s)
            if (c == L'.') c = L',';
    return s;
}

// The INI's text for a value ("1.85"), and back.
inline std::string iniText(int v, Unit u) {
    char b[32];
    const double d = v / unitScale(u);
    snprintf(b, sizeof(b), "%g", d);
    return b;
}
inline int iniValue(const std::string& text, const Range& r, int fallback) {
    if (text.empty()) return fallback;
    char* end = nullptr;
    const double d = strtod(text.c_str(), &end);
    if (end == text.c_str()) return fallback;
    return clampTo(r, static_cast<int>(std::lround(d * unitScale(r.unit))));
}

// "$1,234,567", or in German "1.234.567 $".
inline std::wstring dollars(long long v, bool german = false) {
    std::wstring digits = std::to_wstring(v < 0 ? -v : v), out;
    for (size_t i = 0; i < digits.size(); i++) {
        if (i && (digits.size() - i) % 3 == 0) out += german ? L'.' : L',';
        out += digits[i];
    }
    if (german) return (v < 0 ? L"-" : L"") + out + L" $";
    return (v < 0 ? L"-$" : L"$") + out;
}

// The vertical push of a jump REACH times as high as the game's (Rate10), in m/s: height goes with the square of
// the speed, and the game's own jump leaves the ground at about 5 m/s.
inline float jumpPush(int reach) { return 5.f * std::sqrt(reach / 10.f); }

// The character's hash as the game names it, joaat (the lower-cased Jenkins one-at-a-time hash the game uses).
inline uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) {
        char c = *s >= 'A' && *s <= 'Z' ? static_cast<char>(*s - 'A' + 'a') : *s;
        h += static_cast<uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// 1 Jason, 2 Lucia, 0 when HASH is neither of the names tried (the plugin logs it once, to learn the real one).
inline int characterOf(uint32_t hash) {
    for (const char* n : {"jason", "player_jason", "char_jason", "jason_duval"})
        if (hash == joaat(n)) return 1;
    for (const char* n : {"lucia", "player_lucia", "char_lucia", "lucia_caminos"})
        if (hash == joaat(n)) return 2;
    return 0;
}

}  // namespace luz::menu
