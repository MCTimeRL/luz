// LuzMenu's player features as data: what the card wants (written on the render thread), what the script thread
// sees in the game (a snapshot, written every frame), and the one-off actions between them. Nothing here calls the
// game, so it is shared by the plugin, the offline render (tests/menushot.cpp) and the tests.
#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace luz::menu {

// The features that stay on (held every frame while on). The order is LuzMenu.ini's.
enum Feature {
    kGod,
    kNoRagdoll,
    kInvisible,
    kNeverWanted,
    kPoliceIgnore,
    kEveryoneIgnore,
    kStamina,
    kRun,  // 0 off, else an index into kRunRates + 1
    kSuperJump,
    kFreeze,
    kFeatureCount
};

// The INI key of each feature ([player] in LuzMenu.ini).
inline const char* const kFeatureKeys[kFeatureCount] = {"god",     "noRagdoll", "invisible", "neverWanted",
                                                        "policeIgnore", "everyoneIgnore", "stamina", "run",
                                                        "superJump", "freeze"};
// Whether it is put back on at the next start (freeze never is: you would start stuck).
inline constexpr bool kRestored[kFeatureCount] = {true, true, true, true, true, true, true, true, true, false};

// Run: the move rate for each step after Off (ViceHook's ViceMenu's rates).
inline constexpr float kRunRates[] = {1.25f, 1.5f, 2.0f, 2.5f, 3.0f};
inline constexpr int kRunSteps = 1 + static_cast<int>(sizeof(kRunRates) / sizeof(kRunRates[0]));

// One-off actions, done on the script thread in the next frame.
enum class Act { Heal, Launch, AddCash, BringOther, SetWanted };
struct Action {
    Act act;
    int arg = 0;  // SetWanted: the level
};

// What the game shows now. Written by the script thread every frame.
struct Snapshot {
    bool inWorld = false;         // the player exists (not a loading screen)
    int character = 0;            // 0 not known, 1 Jason, 2 Lucia
    uint32_t characterHash = 0;   // VI_GET_PLAYER_CHARACTER_HASH, raw
    float health = 0, healthMax = 0;
    float vital[6] = {}, vitalMax[6] = {};
    int wanted = 0, maxWanted = 5;
    bool cashKnown = false;
    long long cash = 0;
    bool otherAvailable = false;  // the character you don't play is in the world
    bool hasNatives = false;      // LuzHook gave LuzMenu its native exports
    bool hasCashCheat = false;    // ... and addStoryCash
};

// A result of an action, for the card to show ("Healed", "+$250,000").
struct Result {
    std::string what;  // English; the card translates
    bool ok = true;
    long long before = 0, after = 0;  // AddCash
};

// Between the render thread (the card) and the script thread (the game).
class Shared {
public:
    std::atomic<int> want[kFeatureCount] = {};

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

// "x1.25" for a run step (0: "Off" is the card's to translate).
inline std::wstring runLabel(int step) {
    if (step <= 0 || step >= kRunSteps) return L"Off";
    wchar_t b[16];
    swprintf_s(b, L"x%g", static_cast<double>(kRunRates[step - 1]));
    return b;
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
