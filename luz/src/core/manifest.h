// A mod's manifest (<mod>.luz.json, manifests/luz.schema.json) read whole, and the INI file its settings live in.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "core/json.h"

namespace luz {

enum class SettingType { Toggle, Choice, Slider, Key, Info };

struct Option {
    std::string value, label;
};

struct Setting {
    SettingType type = SettingType::Info;
    std::string label, setting, help;  // setting: "section.key" in the settings file
    std::string def;                   // the value when the file has none ("": the first option, min, off)
    std::string on = "1", off = "0";   // toggle
    std::vector<Option> options;       // choice
    double min = 0, max = 1, step = 1; // slider
    std::string format;                // slider: printf format of the value, "%g" when empty
    std::vector<std::string> labels;   // slider: a name for each step from min ("None", "Normal", ...)
};

struct Page {
    std::string title;
    std::vector<Setting> items;
};

struct Hotkey {
    std::string key, what, setting;
};

struct Manifest {
    ManifestInfo info;
    std::string logo;  // Optional local image filename beside the manifest.
    bool liveUnload = false;
    std::string settingsFile;         // relative to the mod's folder, or absolute; %VARIABLES% are expanded
    std::string settingsFormat = "ini"; // ini: "section.key" settings; keyvalue: key=value lines, no sections
    std::string keyFormat = "name";   // how key settings are written: name ("F4", "NUMPAD8") or vk ("115")
    std::string applies = "restart";  // live, reload or restart
    // Translations of the manifest's own texts: language ("de") -> English text -> translated text.
    std::map<std::string, std::map<std::string, std::string>> i18n;
    std::vector<Hotkey> hotkeys;
    std::vector<Page> pages;
};

// Reads the manifest at PATH. Items it doesn't know are left out; ERR says why the whole file was refused.
bool readManifest(const std::wstring& path, Manifest& out, std::string* err);

// The settings file of a manifest in DIR (mods\Luz, where the manifests are): settingsFile with %VARIABLES% expanded,
// relative to DIR ("settings\\LuzMenu.ini") or absolute. "" when it has none.
std::wstring settingsPath(const Manifest& m, const std::wstring& dir);
// A setting's value in the mod's settings file, in the manifest's format; FALLBACK when it isn't there.
std::string settingGet(const Manifest& m, const std::wstring& file, const std::string& key, const std::string& fallback);
// Writes it, the file's other lines as they were. False when it couldn't.
bool settingSet(const Manifest& m, const std::wstring& file, const std::string& key, const std::string& value);
// TEXT in LANG from the manifest's i18n, or TEXT itself.
std::string translate(const Manifest& m, const std::string& lang, const std::string& text);

// A file of key=value lines (no sections): KEY's value, FALLBACK when it isn't there.
std::string kvGet(const std::wstring& file, const std::string& key, const std::string& fallback = {});
// Sets KEY (replacing its line, or adding one at the end); the other lines stay as they are.
bool kvSet(const std::wstring& file, const std::string& key, const std::string& value);

// "section.key" of SETTING in the INI file at INI; FALLBACK when it isn't there.
std::string iniGet(const std::wstring& ini, const std::string& sectionKey, const std::string& fallback = {});
// Writes it (the file's other lines stay as they are). False when Windows refused.
bool iniSet(const std::wstring& ini, const std::string& sectionKey, const std::string& value);

}  // namespace luz
