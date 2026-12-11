// What Luz keeps between games, in the folder Luz beside it: profiles (which mods are on) and the session (what was
// changed in this game, to offer undoing it when the game did not close normally).
#pragma once
#include <string>
#include <vector>

namespace luz {

// ---- Profiles: profiles.txt, one line per profile: name=ViceMenu.asi,worldsmith.dll -----------------------------

struct Profile {
    std::wstring name;
    std::vector<std::wstring> on;  // the file names (as when on) of the mods that are on
};

std::vector<Profile> loadProfiles(const std::wstring& file);
bool saveProfiles(const std::wstring& file, const std::vector<Profile>& profiles);

// ---- Session: session.txt ----------------------------------------------------------------------------------------

// One change made in Luz: a mod switched (SETTING empty, BEFORE/AFTER "1" on, "0" off) or a setting written.
struct Change {
    std::wstring mod;      // the mod's file name when on
    std::string setting;   // "" for on/off
    std::string before, after;
};

// Starts this game's session in FILE. When the last game's session did not end (the game crashed, or was killed)
// and it changed anything, those changes go into CRASHED.
void beginSession(const std::wstring& file, std::vector<Change>* crashed);
// Adds a change to this session. A change of something already changed keeps its first BEFORE; one back to it
// is dropped.
void recordChange(const std::wstring& file, const Change& c);
// This game closed normally.
void endSession(const std::wstring& file);

}  // namespace luz
