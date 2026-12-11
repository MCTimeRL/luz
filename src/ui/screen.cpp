#include "ui/screen.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

#include "core/keys.h"

using Microsoft::WRL::ComPtr;

namespace luz::ui {
namespace {

constexpr Rgb kPink{255, 64, 160}, kAqua{40, 210, 220}, kAmber{255, 170, 60}, kViolet{160, 100, 255},
    kCoral{255, 104, 84};
constexpr Rgb kPalette[5] = {kPink, kAqua, kAmber, kViolet, kCoral};
constexpr const wchar_t* kLuzVersion = L"0.3";
constexpr const wchar_t* kUi = L"Segoe UI Variable Text";
constexpr const wchar_t* kUiDisplay = L"Segoe UI Variable Display";

// Layout at 1440p; everything is times s = height / 1440.
constexpr float kCardW = 780, kMargin = 48, kRadius = 26, kPad = 40;
constexpr float kTitleY = 178, kListY = 214, kDetailH = 236, kFootH = 92;
constexpr float kModRowH = 88, kSetRowH = 70, kHeadRowH = 64;

// How long after the last change Luz has the plugins reloaded, so a run of changes is one reload.
constexpr double kReloadDelay = 0.9;

D2D1_COLOR_F rgba(float r, float g, float b, float a = 1) { return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a); }
D2D1_COLOR_F white(float a = 1) { return D2D1::ColorF(1, 1, 1, a); }
D2D1_COLOR_F ink(float a = 1) { return rgba(28, 24, 48, a); }
D2D1_COLOR_F withA(D2D1_COLOR_F c, float a) { return D2D1::ColorF(c.r, c.g, c.b, c.a * a); }
D2D1_COLOR_F amber(float a = 1) { return rgba(255, 196, 120, a); }
D2D1_COLOR_F red(float a = 1) { return rgba(255, 120, 110, a); }
D2D1_COLOR_F green(float a = 1) { return rgba(120, 230, 170, a); }

std::wstring upper(const std::wstring& s) {
    if (s.empty()) return s;
    std::wstring out(s.size() + 8, L'\0');
    int n = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_UPPERCASE, s.c_str(), static_cast<int>(s.size()), out.data(),
                          static_cast<int>(out.size()), nullptr, nullptr, 0);
    out.resize(n > 0 ? n : 0);
    return out;
}

std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

float clamp01(double v) { return static_cast<float>(v < 0 ? 0 : v > 1 ? 1 : v); }
float easeOut(float v) { return 1 - (1 - v) * (1 - v) * (1 - v); }
float approach(float v, float to, double dt, double rate) {
    return v + (to - v) * (1 - static_cast<float>(std::exp(-dt * rate)));
}

// A neon tube starting: it stutters, then holds.
float ignite(double dt) {
    static const struct {
        float t, v;
    } keys[] = {{0, 0}, {0.04f, 0.8f}, {0.07f, 0.1f}, {0.12f, 1}, {0.15f, 0.3f}, {0.22f, 1}};
    float v = 0;
    for (const auto& k : keys)
        if (dt >= k.t) v = k.v;
    return v;
}

Font font(const wchar_t* family, float size, DWRITE_FONT_WEIGHT w = DWRITE_FONT_WEIGHT_NORMAL,
          DWRITE_FONT_STRETCH st = DWRITE_FONT_STRETCH_NORMAL, float spacing = 0, float maxWidth = 0, bool wrap = false) {
    Font f;
    f.family = family;
    f.size = size;
    f.weight = w;
    f.stretch = st;
    f.spacing = spacing;
    f.maxWidth = maxWidth;
    f.wrap = wrap;
    return f;
}

Font heading(float size, float s) {
    return font(L"Bahnschrift", size * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 0.5f * s);
}

std::string sliderValue(const Setting& it, double v) {
    char b[64];
    bool whole = std::floor(it.step) == it.step && std::floor(it.min) == it.min;
    if (whole) snprintf(b, sizeof(b), "%ld", std::lround(v));
    else snprintf(b, sizeof(b), "%g", v);
    return b;
}

int choiceIndex(const Setting& it, const std::string& v) {
    for (size_t i = 0; i < it.options.size(); i++)
        if (it.options[i].value == v) return static_cast<int>(i);
    return -1;
}

std::string fallbackOf(const Setting& it) {
    if (!it.def.empty()) return it.def;
    switch (it.type) {
    case SettingType::Toggle: return it.off;
    case SettingType::Choice: return it.options.empty() ? "" : it.options.front().value;
    case SettingType::Slider: return sliderValue(it, it.min);
    default: return "";
    }
}

void sendKey(WORD vk, bool up) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = KEYEVENTF_EXTENDEDKEY | (up ? KEYEVENTF_KEYUP : 0);
    SendInput(1, &in, sizeof(in));
}

bool gameInFront() {
    DWORD pid = 0;
    HWND fg = GetForegroundWindow();
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return fg && pid == GetCurrentProcessId();
}

// Luz's own words in German. Anything not here stays English.
const std::map<std::wstring, std::wstring>& german() {
    static const std::map<std::wstring, std::wstring> t = {
        {L"MODS", L"MODS"},
        {L"PROFILES", L"PROFILE"},
        {L"LUZ", L"LUZ"},
        {L"SAFE START", L"SICHERER START"},
        {L" OF ", L" VON "},
        {L" ON", L" AN"},
        {L"Plugin", L"Plugin"},
        {L"Layer mod", L"Layer-Mod"},
        {L"Settings", L"Einstellungen"},
        {L"by ", L"von "},
        {L"On", L"An"},
        {L"Off", L"Aus"},
        {L"NONE", L"KEINE"},
        {L"PRESS A KEY", L"TASTE DRÜCKEN"},
        {L"No mods beside Luz.asi yet", L"Noch keine Mods neben Luz.asi"},
        {L"No description yet: a .luz.json manifest beside it can describe it and its settings.",
         L"Noch keine Beschreibung: Ein .luz.json-Manifest daneben kann sie und ihre Einstellungen beschreiben."},
        {L"Switching on now…", L"Wird jetzt eingeschaltet …"},
        {L"Switching off now…", L"Wird jetzt ausgeschaltet …"},
        {L"Switched on: press Insert to load it", L"Eingeschaltet: Einfg lädt es"},
        {L"Switched off: press Insert to unload it", L"Ausgeschaltet: Einfg entlädt es"},
        {L"Loads at the next game start", L"Lädt beim nächsten Spielstart"},
        {L"Unloads at the next game start", L"Entlädt beim nächsten Spielstart"},
        {L"Could not rename the file", L"Die Datei ließ sich nicht umbenennen"},
        {L"Applied", L"Übernommen"},
        {L"Applying…", L"Wird übernommen …"},
        {L"Saved: press Insert to apply", L"Gespeichert: Einfg übernimmt es"},
        {L"Saved: applies at the next game start", L"Gespeichert: wirkt beim nächsten Spielstart"},
        {L"Could not write ", L"Konnte nicht schreiben: "},
        {L"Press the key to use. Esc keeps the one it has.", L"Drück die neue Taste. Esc behält die alte."},
        {L" is also: ", L" ist auch: "},
        {L"Key conflict: ", L"Tastenkonflikt: "},
        {L"SETTINGS", L"EINSTELLUNGEN"},
        {L"SWITCH", L"SCHALTEN"},
        {L"CLOSE", L"SCHLIESSEN"},
        {L"KEEP", L"BEHALTEN"},
        {L"CHANGE", L"ÄNDERN"},
        {L"BACK", L"ZURÜCK"},
        {L"APPLY", L"ANWENDEN"},
        {L"DELETE", L"LÖSCHEN"},
        {L"CHOOSE", L"WÄHLEN"},
        {L"SAVE", L"SICHERN"},
        {L"Save the mods that are on now", L"Aktuelle Mods sichern"},
        {L"as a new profile", L"als neues Profil"},
        {L"NEW PROFILE", L"NEUES PROFIL"},
        {L" mods on", L" Mods an"},
        {L"1 mod on", L"1 Mod an"},
        {L"No mod on", L"Keine Mod an"},
        {L"ACTIVE", L"AKTIV"},
        {L"On: ", L"An: "},
        {L"nothing but the hook and Luz", L"nur der Hook und Luz"},
        {L"Saves which mods are on now. Num 5 on a profile switches every mod to it; the profile key does the same "
         L"from anywhere in the game, without opening Luz.",
         L"Sichert, welche Mods gerade an sind. Num 5 auf einem Profil schaltet alle Mods so; die Profil-Taste macht "
         L"das überall im Spiel, ohne Luz zu öffnen."},
        {L"Press again to delete it", L"Nochmal drücken zum Löschen"},
        {L"Profile saved", L"Profil gesichert"},
        {L"Profile deleted", L"Profil gelöscht"},
        {L"Could not save profiles.txt", L"profiles.txt ließ sich nicht schreiben"},
        {L"PROFILE", L"PROFIL"},
        {L" on, ", L" an, "},
        {L" off", L" aus"},
        {L"Already like this", L"Schon so"},
        {L"No profiles yet: open Luz, Profiles", L"Noch keine Profile: Luz öffnen, Profile"},
        {L"CHANGES APPLIED", L"ÄNDERUNGEN ÜBERNOMMEN"},
        {L"The plugins were reloaded", L"Die Plugins wurden neu geladen"},
        {L"Could not reload the plugins: press Insert", L"Plugins nicht neu geladen: Einfg drücken"},
        {L"The last game did not close normally", L"Das letzte Spiel wurde nicht normal beendet"},
        {L"Undo these changes", L"Rückgängig machen"},
        {L"switches the mods back, writes the old settings", L"schaltet die Mods zurück, schreibt die alten Werte"},
        {L"Keep them", L"Behalten"},
        {L"and play on as it is", L"und so weiterspielen"},
        {L" switched on", L" eingeschaltet"},
        {L" switched off", L" ausgeschaltet"},
        {L"Changed in Luz during the last game, which then crashed. If one of them caused it, undo them.",
         L"Im letzten Spiel in Luz geändert, danach stürzte es ab. War eine davon schuld: rückgängig machen."},
        {L"Undone", L"Rückgängig gemacht"},
        {L"TABS", L"TABS"},
    };
    return t;
}

}  // namespace

// ---- Start ------------------------------------------------------------------------------------------------------

Screen::Screen(std::wstring dir, std::wstring host, std::wstring self, std::wstring hostName,
               std::wstring hostVersion)
    : dir_(std::move(dir)), host_(std::move(host)), self_(std::move(self)), hostName_(std::move(hostName)),
      hostVersion_(std::move(hostVersion)) {
    luzDir_ = dir_ + L"\\Luz";
    CreateDirectoryW(luzDir_.c_str(), nullptr);

    // Luz's own settings, as a manifest, so they are shown and kept like any mod's.
    Manifest& m = luzManifest_;
    m.info.name = "Luz";
    m.settingsFile = "Luz.ini";
    m.applies = "live";
    auto make = [](SettingType type, const char* label, const char* key, const char* help, const char* def = "") {
        Setting s;
        s.type = type;
        s.label = label;
        s.setting = key;
        s.help = help;
        s.def = def;
        return s;
    };
    Page general{"General", {}};
    Setting lang = make(SettingType::Choice, "Language", "luz.language", "The language of Luz. Automatic follows Windows.",
                        "auto");
    lang.options = {{"auto", "Automatic"}, {"en", "English"}, {"de", "Deutsch"}};
    general.items.push_back(lang);
    general.items.push_back(make(SettingType::Toggle, "Apply at once", "luz.live",
                                 "Plugins switched, and settings that apply when a plugin loads, take effect at once: "
                                 "Luz has ViceHook reload the plugins (Luz comes back where it was). Off: they wait "
                                 "until you press Insert.",
                                 "1"));
    general.items.push_back(make(SettingType::Toggle, "Safe start", "luz.safeStart",
                                 "When a game ends without closing normally (a crash) after you changed mods or "
                                 "settings in Luz, Luz opens at the next start and offers to undo those changes.",
                                 "1"));
    Page keys{"Keys", {}};
    keys.items.push_back(make(SettingType::Key, "Open Luz", "keys.open", "Opens and closes Luz.", "F3"));
    keys.items.push_back(make(SettingType::Key, "Next profile", "keys.profile",
                              "Switches every mod to the next profile, from anywhere in the game.", "F7"));
    m.pages = {general, keys};
    m.i18n["de"] = {
        {"General", "Allgemein"},
        {"Keys", "Tasten"},
        {"Language", "Sprache"},
        {"The language of Luz. Automatic follows Windows.", "Die Sprache von Luz. Automatisch folgt Windows."},
        {"Automatic", "Automatisch"},
        {"Apply at once", "Sofort anwenden"},
        {"Plugins switched, and settings that apply when a plugin loads, take effect at once: Luz has ViceHook reload "
         "the plugins (Luz comes back where it was). Off: they wait until you press Insert.",
         "Geschaltete Plugins und Einstellungen, die beim Laden eines Plugins wirken, gelten sofort: Luz lässt ViceHook "
         "die Plugins neu laden (Luz kommt dahin zurück, wo es war). Aus: Sie warten, bis du Einfg drückst."},
        {"Safe start", "Sicherer Start"},
        {"When a game ends without closing normally (a crash) after you changed mods or settings in Luz, Luz opens at "
         "the next start and offers to undo those changes.",
         "Endet ein Spiel nicht normal (ein Absturz), nachdem du in Luz Mods oder Einstellungen geändert hast, öffnet "
         "sich Luz beim nächsten Start und bietet an, das rückgängig zu machen."},
        {"Open Luz", "Luz öffnen"},
        {"Opens and closes Luz.", "Öffnet und schließt Luz."},
        {"Next profile", "Nächstes Profil"},
        {"Switches every mod to the next profile, from anywhere in the game.",
         "Schaltet alle Mods auf das nächste Profil, überall im Spiel."},
    };
    loadLuzSettings();

    for (const ModFile& f : scanFolder(dir_, host_, self_)) startedOn_[f.name] = f.enabled;
    profiles_ = loadProfiles(luzDir_ + L"\\profiles.txt");

    // Back from a plugin reload that Luz asked for: open again where it was.
    const std::wstring resume = luzDir_ + L"\\resume.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, resume.c_str(), L"rb") == 0 && f) {
        char line[1024];
        ULONGLONG at = 0;
        bool open = false;
        while (fgets(line, sizeof(line), f)) {
            std::string l = line;
            while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
            size_t eq = l.find('=');
            if (eq == std::string::npos) continue;
            std::string k = l.substr(0, eq), v = l.substr(eq + 1);
            if (k == "at") at = _strtoui64(v.c_str(), nullptr, 10);
            else if (k == "open") open = v == "1";
            else if (k == "view") resumeView_ = atoi(v.c_str());
            else if (k == "row") resumeRow_ = atoi(v.c_str());
            else if (k == "mod") resumeMod_ = wide(v);
            else if (k == "started") {
                size_t bar = v.rfind('|');
                if (bar != std::string::npos) resumeStarted_[wide(v.substr(0, bar))] = v.substr(bar + 1) == "1";
            }
        }
        fclose(f);
        DeleteFileW(resume.c_str());
        if (at && GetTickCount64() - at < 30000) {
            for (auto& [name, on] : resumeStarted_) startedOn_[name] = on;
            if (open) want_ = true;
            else resumeToast_ = true, pending_ = true;
        } else {
            resumeView_ = -1;
        }
    }

    // Safe start: did the last game end without closing normally, after changes in Luz?
    beginSession(luzDir_ + L"\\session.txt", safeStart_ ? &safe_ : nullptr);
    if (!safe_.empty()) want_ = true;
}

void Screen::loadLuzSettings() {
    const std::wstring ini = luzIni();
    std::string l = iniGet(ini, "luz.language", "auto");
    if (l == "auto") l = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN ? "de" : "en";
    lang_ = l;
    live_ = iniGet(ini, "luz.live", "1") != "0";
    safeStart_ = iniGet(ini, "luz.safeStart", "1") != "0";
    int open = vkFromName(iniGet(ini, "keys.open", "F3"));
    openVk_ = open ? open : VK_F3;
    profileVk_ = vkFromName(iniGet(ini, "keys.profile", "F7"));
}

std::wstring Screen::tr(const std::wstring& en) const {
    if (lang_ != "de") return en;
    const auto& t = german();
    auto it = t.find(en);
    return it == t.end() ? en : it->second;
}

std::wstring Screen::trm(const Manifest& m, const std::string& en) const { return wide(translate(m, lang_, en)); }

void Screen::key(Key k, int vk) {
    if (k == Key::Open) {
        if (capturing_) return;
        want_ = !want_;
    } else {
        if (!want_ && k != Key::NextProfile) return;
        std::lock_guard<std::mutex> lock(keysLock_);
        keys_.emplace_back(k, vk);
        pending_ = true;
    }
    wake();
}

bool Screen::active() { return want_ || amount_ > 0 || last_ < toastAt_ + 3.2; }

void Screen::onDeviceLost() { drop(); }

void Screen::onGameClosed() {
    if (ended_) return;
    ended_ = true;
    endSession(luzDir_ + L"\\session.txt");
}

void Screen::processExit() { onGameClosed(); }

void Screen::onStop() {
    if (insertDownAt_ >= 0) {
        sendKey(VK_INSERT, true);
        insertDownAt_ = -1;
    }
}

void Screen::drop() {
    s_ = shadowH_ = 0;
    logo_ = shadow_ = switchGlow_ = Sign{};
    for (auto& c : chipGlow_) c = Sign{};
    brush_.Reset();
    card_.Reset();
    highlight_.Reset();
    underline_.Reset();
    fadeTop_.Reset();
    fadeBottom_.Reset();
    glow_.Reset();
    layouts_.clear();
}

// ---- State ------------------------------------------------------------------------------------------------------

void Screen::rescan() {
    std::wstring selName = sel_ < static_cast<int>(mods_.size()) ? mods_[sel_].mod.name : L"";
    mods_.clear();
    locked_.clear();
    for (ModFile& m : scanFolder(dir_, host_, self_)) {
        if (m.locked) {
            locked_.push_back(m);
            continue;
        }
        ModRow r;
        r.mod = m;
        std::wstring mp = manifestPath(m);
        r.hasManifest = !mp.empty() && readManifest(mp, r.manifest, nullptr);
        const ManifestInfo& info = r.manifest.info;
        r.name = r.hasManifest && !info.name.empty() ? wide(info.name) : m.stem();
        r.sub = m.kind == ModKind::HookPlugin ? tr(L"Plugin") : tr(L"Layer mod");
        if (r.hasManifest && !info.version.empty()) r.sub += L"  ·  " + wide(info.version);
        if (r.hasManifest && !r.manifest.pages.empty()) r.sub += L"  ·  " + tr(L"Settings");
        r.meta = m.name;
        if (r.hasManifest && !info.author.empty()) r.meta += L"  ·  " + tr(L"by ") + wide(info.author);
        r.desc = r.hasManifest ? trm(r.manifest, info.description) : L"";
        r.color = static_cast<int>(mods_.size()) % 5;
        auto it = startedOn_.find(m.name);
        if (it == startedOn_.end()) it = startedOn_.emplace(m.name, m.enabled).first;
        r.startedOn = it->second;
        r.knob = m.enabled ? 1.f : 0.f;
        mods_.push_back(std::move(r));
    }
    sel_ = 0;
    for (int i = 0; i < static_cast<int>(mods_.size()); i++)
        if (mods_[i].mod.name == selName) sel_ = i;
    findConflicts();
}

int Screen::keyVk(const Manifest& m, const std::string& value) const {
    if (value.empty()) return 0;
    if (m.keyFormat == "vk") return atoi(value.c_str());
    if (m.keyFormat == "hex") return static_cast<int>(strtol(value.c_str(), nullptr, 16));
    return vkFromName(value);
}

std::string Screen::keyValue(const Manifest& m, int vk) const {
    char b[16];
    if (m.keyFormat == "vk") return std::to_string(vk);
    if (m.keyFormat == "hex") {
        snprintf(b, sizeof(b), "%x", vk);
        return b;
    }
    return vkName(vk);
}

// Every key a mod, ViceHook or Luz uses, and the pairs of them that clash.
void Screen::findConflicts() {
    keyUses_.clear();
    conflicts_.clear();
    keyUses_.push_back({VK_INSERT, hostName_, host_, L"Reload plugins", ""});
    keyUses_.push_back({VK_OEM_3, hostName_, host_, L"Console", ""});
    keyUses_.push_back({openVk_, L"Luz", self_, trm(luzManifest_, "Open Luz"), "keys.open"});
    if (profileVk_) keyUses_.push_back({profileVk_, L"Luz", self_, trm(luzManifest_, "Next profile"), "keys.profile"});
    for (const ModRow& r : mods_) {
        if (!r.mod.enabled || !r.hasManifest) continue;
        const Manifest& m = r.manifest;
        const std::wstring file = settingsPath(m, r.mod.dir);
        std::set<std::string> held;
        for (const luz::Page& p : m.pages)
            for (const Setting& it : p.items) {
                if (it.type != SettingType::Key) continue;
                held.insert(it.setting);
                int vk = keyVk(m, file.empty() ? fallbackOf(it) : settingGet(m, file, it.setting, fallbackOf(it)));
                if (vk) keyUses_.push_back({vk, r.name, r.mod.name, trm(m, it.label), it.setting});
            }
        for (const Hotkey& h : m.hotkeys) {
            if (!h.setting.empty() && held.count(h.setting)) continue;
            int vk = vkFromName(h.key);
            if (vk) keyUses_.push_back({vk, r.name, r.mod.name, trm(m, h.what), ""});
        }
    }
    for (size_t i = 0; i < keyUses_.size(); i++)
        for (size_t j = 0; j < keyUses_.size(); j++) {
            if (i == j || keyUses_[i].vk != keyUses_[j].vk) continue;
            const KeyUse &a = keyUses_[i], &b = keyUses_[j];
            if (a.ownerFile == b.ownerFile && a.setting == b.setting && a.what == b.what) continue;
            // ViceHook's own keys win over everyone's; it is the other side that has to move.
            if (a.ownerFile == host_) continue;
            conflicts_[a.ownerFile].emplace_back(a, b);
        }
}

const std::pair<Screen::KeyUse, Screen::KeyUse>* Screen::conflictOf(const std::wstring& file,
                                                                   const std::string& setting) const {
    auto it = conflicts_.find(file);
    if (it == conflicts_.end()) return nullptr;
    for (const auto& p : it->second)
        if (setting.empty() || p.first.setting == setting) return &p;
    return nullptr;
}

bool Screen::selectable(const SetRow& r) const {
    return r.action || (!r.header && r.item && r.item->type != SettingType::Info);
}

Screen::ModRow* Screen::currentMod() { return sel_ < static_cast<int>(mods_.size()) ? &mods_[sel_] : nullptr; }

void Screen::buildSettings(const Manifest& m, const std::wstring& file, const std::wstring& mod) {
    rows_.clear();
    rowsManifest_ = &m;
    rowsFile_ = file;
    rowsMod_ = mod;
    for (const luz::Page& p : m.pages) {
        SetRow h;
        h.header = true;
        h.title = upper(trm(m, p.title));
        rows_.push_back(h);
        for (const Setting& it : p.items) {
            SetRow r;
            r.item = &it;
            const std::string fb = fallbackOf(it);
            r.value = it.type == SettingType::Info || file.empty() ? fb : settingGet(m, file, it.setting, fb);
            r.knob = r.value == it.on ? 1.f : 0.f;
            if (it.type == SettingType::Slider)
                r.shown = clamp01((atof(r.value.c_str()) - it.min) / (it.max - it.min));
            rows_.push_back(std::move(r));
        }
    }
}

void Screen::buildProfiles() {
    rows_.clear();
    rowsManifest_ = nullptr;
    for (int i = 0; i < static_cast<int>(profiles_.size()); i++) {
        SetRow r;
        r.action = true;
        r.index = i;
        r.title = profiles_[i].name;
        const size_t n = profiles_[i].on.size();
        r.sub = n == 0 ? tr(L"No mod on") : n == 1 ? tr(L"1 mod on") : std::to_wstring(n) + tr(L" mods on");
        rows_.push_back(r);
    }
    SetRow add;
    add.action = true;
    add.index = -1;
    add.title = tr(L"Save the mods that are on now");
    add.sub = tr(L"as a new profile");
    rows_.push_back(add);
}

void Screen::buildSafe() {
    rows_.clear();
    rowsManifest_ = nullptr;
    SetRow h;
    h.header = true;
    h.title = upper(tr(L"The last game did not close normally"));
    rows_.push_back(h);
    for (const Change& c : safe_) {
        SetRow r;
        r.title = changeText(c);
        rows_.push_back(r);
    }
    SetRow undo;
    undo.action = true;
    undo.index = 0;
    undo.title = tr(L"Undo these changes");
    undo.sub = tr(L"switches the mods back, writes the old settings");
    rows_.push_back(undo);
    SetRow keep = undo;
    keep.index = 1;
    keep.title = tr(L"Keep them");
    keep.sub = tr(L"and play on as it is");
    rows_.push_back(keep);
}

std::wstring Screen::changeText(const Change& c) const {
    const ModRow* row = nullptr;
    for (const ModRow& r : mods_)
        if (r.mod.name == c.mod) row = &r;
    std::wstring name = row ? row->name : c.mod;
    if (c.setting.empty()) return name + tr(c.after == "1" ? L" switched on" : L" switched off");
    std::wstring label = wide(c.setting), before = wide(c.before), after = wide(c.after);
    if (row)
        for (const luz::Page& p : row->manifest.pages)
            for (const Setting& it : p.items) {
                if (it.setting != c.setting) continue;
                label = trm(row->manifest, it.label);
                auto show = [&](const std::string& v) -> std::wstring {
                    if (it.type == SettingType::Toggle) return tr(v == it.on ? L"On" : L"Off");
                    if (it.type == SettingType::Choice) {
                        int i = choiceIndex(it, v);
                        if (i >= 0) return trm(row->manifest, it.options[i].label);
                    }
                    if (it.type == SettingType::Key) return wide(vkLabel(keyVk(row->manifest, v)));
                    return wide(v);
                };
                before = show(c.before);
                after = show(c.after);
            }
    return name + L"  ·  " + label + L":  " + before + L"  →  " + after;
}

void Screen::showView(View v, double t, int dir) {
    view_ = v;
    pageAt_ = t;
    pageDir_ = dir;
    capturing_ = false;
    scroll_ = 0;
    hlY_ = -1;
    status_.clear();
    deleteArmed_ = -1;
    setSel_ = 0;
    if (v == View::Profiles) buildProfiles();
    else if (v == View::Safe) buildSafe();
    else if (v == View::Luz) buildSettings(luzManifest_, luzIni(), self_);
    while (setSel_ < static_cast<int>(rows_.size()) && !selectable(rows_[setSel_])) setSel_++;
}

void Screen::moveSel(int dir) {
    status_.clear();
    deleteArmed_ = -1;
    if (view_ == View::Mods) {
        const int n = static_cast<int>(mods_.size());
        if (n) sel_ = (sel_ + n + dir) % n;
        return;
    }
    const int n = static_cast<int>(rows_.size());
    for (int i = 1; i <= n; i++) {
        int j = ((setSel_ + dir * i) % n + n) % n;
        if (selectable(rows_[j])) {
            setSel_ = j;
            return;
        }
    }
}

void Screen::toast(const std::wstring& title, const std::wstring& sub, double t) {
    toastTitle_ = title;
    toastSub_ = sub;
    toastAt_ = t;
    wake();
}

void Screen::scheduleReload(double t) {
    if (!live_) return;
    reloadAt_ = t + kReloadDelay;
}

void Screen::saveResume() {
    std::string out = "at=" + std::to_string(GetTickCount64()) + "\r\n";
    out += std::string("open=") + (want_ ? "1" : "0") + "\r\n";
    out += "view=" + std::to_string(static_cast<int>(view_)) + "\r\n";
    out += "row=" + std::to_string(view_ == View::Mods ? sel_ : setSel_) + "\r\n";
    if (const ModRow* m = sel_ < static_cast<int>(mods_.size()) ? &mods_[sel_] : nullptr) out += "mod=" + utf8(m->mod.name) + "\r\n";
    // A layer mod switched in this game still loads only at the next start: keep saying so after the reload.
    for (const ModRow& r : mods_)
        if (r.mod.kind == ModKind::LayerDll && r.startedOn != r.mod.enabled)
            out += "started=" + utf8(r.mod.name) + "|" + (r.startedOn ? "1" : "0") + "\r\n";
    FILE* f = nullptr;
    if (_wfopen_s(&f, (luzDir_ + L"\\resume.txt").c_str(), L"wb") == 0 && f) {
        fwrite(out.data(), 1, out.size(), f);
        fclose(f);
    }
}

// Has ViceHook reload every plugin: its own export when it has one, else its reload key, Insert.
void Screen::reloadNow(double t) {
    saveResume();
    using ReloadFn = void (*)();
    HMODULE hook = GetModuleHandleW(host_.c_str());
    if (auto fn = hook ? reinterpret_cast<ReloadFn>(GetProcAddress(hook, "pluginsReload")) : nullptr) {
        fn();
    } else {
        sendKey(VK_INSERT, false);
        insertDownAt_ = t;
    }
    reloadSentAt_ = t;
}

void Screen::write(SetRow& r, const std::string& before, double t) {
    const Manifest& m = *rowsManifest_;
    if (rowsFile_.empty() || !settingSet(m, rowsFile_, r.item->setting, r.value)) {
        status_ = tr(L"Could not write ") +
                  (rowsFile_.empty() ? wide(m.settingsFile) : rowsFile_.substr(rowsFile_.find_last_of(L'\\') + 1));
        statusColor_ = red();
        return;
    }
    if (view_ == View::Luz) {
        loadLuzSettings();
        findConflicts();
        if (r.item->setting == "luz.language") {  // every text again, in the new language
            const int at = setSel_;
            buildSettings(luzManifest_, luzIni(), self_);
            setSel_ = at;
            rescan();
        }
        status_ = tr(L"Applied");
        statusColor_ = green();
        return;
    }
    if (safeStart_) recordChange(luzDir_ + L"\\session.txt", {rowsMod_, r.item->setting, before, r.value});
    if (r.item->type == SettingType::Key) findConflicts();
    const std::string& a = m.applies;
    if (a == "live") {
        status_ = tr(L"Applied");
        statusColor_ = green();
    } else if (a == "reload") {
        status_ = live_ ? tr(L"Applying…") : tr(L"Saved: press Insert to apply");
        statusColor_ = amber();
        scheduleReload(t);
    } else {
        status_ = tr(L"Saved: applies at the next game start");
        statusColor_ = amber();
    }
}

void Screen::change(SetRow& r, int dir, double t) {
    const Setting& it = *r.item;
    const std::string before = r.value;
    switch (it.type) {
    case SettingType::Toggle: {
        std::string v = dir == 0 ? (r.value == it.on ? it.off : it.on) : dir > 0 ? it.on : it.off;
        if (v == r.value) return;
        r.value = v;
        break;
    }
    case SettingType::Choice: {
        const int n = static_cast<int>(it.options.size());
        if (!n) return;
        int i = choiceIndex(it, r.value);
        i = i < 0 ? 0 : ((i + (dir == 0 ? 1 : dir)) % n + n) % n;
        r.value = it.options[i].value;
        break;
    }
    case SettingType::Slider: {
        double v = atof(r.value.c_str()) + (dir == 0 ? 1 : dir) * it.step;
        v = std::min(it.max, std::max(it.min, v));
        std::string nv = sliderValue(it, v);
        if (nv == r.value) return;
        r.value = nv;
        break;
    }
    default: return;
    }
    write(r, before, t);
}

void Screen::switchMod(ModRow& r, bool on, double t) {
    if (r.mod.enabled == on) return;
    std::wstring err;
    if (!setEnabled(r.mod, on, &err)) {
        r.error = err.empty() ? tr(L"Could not rename the file") : err;
        return;
    }
    r.error.clear();
    if (safeStart_) recordChange(luzDir_ + L"\\session.txt", {r.mod.name, "", on ? "0" : "1", on ? "1" : "0"});
    if (r.mod.kind == ModKind::HookPlugin) scheduleReload(t);
}

void Screen::applyProfile(int i, double t) {
    if (i < 0 || i >= static_cast<int>(profiles_.size())) return;
    const Profile& p = profiles_[i];
    int on = 0, off = 0;
    for (ModRow& r : mods_) {
        const bool want = std::find(p.on.begin(), p.on.end(), r.mod.name) != p.on.end();
        if (r.mod.enabled == want) continue;
        switchMod(r, want, t);
        if (r.mod.enabled == want) (want ? on : off)++;
    }
    findConflicts();
    std::wstring sub = on || off ? std::to_wstring(on) + tr(L" on, ") + std::to_wstring(off) + tr(L" off")
                                 : tr(L"Already like this");
    if (want_ && view_ == View::Profiles) {
        status_ = sub;
        statusColor_ = green();
    }
    toast(tr(L"PROFILE") + L"  ·  " + upper(p.name), sub, t);
}

void Screen::undoCrashed(double t) {
    for (const Change& c : safe_) {
        for (ModRow& r : mods_) {
            if (r.mod.name != c.mod) continue;
            if (c.setting.empty()) {
                std::wstring err;
                if (setEnabled(r.mod, c.before == "1", &err) && r.mod.kind == ModKind::HookPlugin) scheduleReload(t);
            } else if (r.hasManifest) {
                const std::wstring file = settingsPath(r.manifest, r.mod.dir);
                if (!file.empty()) settingSet(r.manifest, file, c.setting, c.before);
                if (r.manifest.applies == "reload") scheduleReload(t);
            }
        }
    }
    safe_.clear();
    findConflicts();
    toast(upper(tr(L"Undone")), L"", t);
}

void Screen::openNow(double t) {
    isOpen_ = true;
    openedAt_ = t;
    pageAt_ = -10;
    capturing_ = false;
    scroll_ = 0;
    hlY_ = -1;
    status_.clear();
    view_ = View::Mods;
    profiles_ = loadProfiles(luzDir_ + L"\\profiles.txt");
    rescan();
    if (!safe_.empty()) {
        showView(View::Safe, t, 1);
        pageAt_ = -10;
        return;
    }
    if (resumeView_ < 0) return;
    // Back from a reload: where it was, without the opening animation.
    for (int i = 0; i < static_cast<int>(mods_.size()); i++)
        if (mods_[i].mod.name == resumeMod_) sel_ = i;
    const View v = static_cast<View>(resumeView_);
    if (v == View::ModSettings && sel_ < static_cast<int>(mods_.size()) && mods_[sel_].hasManifest) {
        ModRow& r = mods_[sel_];
        buildSettings(r.manifest, settingsPath(r.manifest, r.mod.dir), r.mod.name);
        view_ = v;
        if (resumeRow_ >= 0 && resumeRow_ < static_cast<int>(rows_.size()) && selectable(rows_[resumeRow_]))
            setSel_ = resumeRow_;
    } else if (v == View::Profiles || v == View::Luz) {
        showView(v, t, 1);
        if (resumeRow_ >= 0 && resumeRow_ < static_cast<int>(rows_.size()) && selectable(rows_[resumeRow_]))
            setSel_ = resumeRow_;
    } else if (v == View::Mods && resumeRow_ >= 0 && resumeRow_ < static_cast<int>(mods_.size())) {
        sel_ = resumeRow_;
    }
    pageAt_ = -10;
    amount_ = 1;
    openedAt_ = t - 5;
    resumeView_ = -1;
}

void Screen::onKey(Key k, int vk, double t) {
    if (k == Key::NextProfile) {
        if (!isOpen_) rescan();
        if (profiles_.empty()) {
            toast(tr(L"PROFILE"), tr(L"No profiles yet: open Luz, Profiles"), t);
            return;
        }
        int active = -1;
        for (int i = 0; i < static_cast<int>(profiles_.size()) && active < 0; i++) {
            std::set<std::wstring> want(profiles_[i].on.begin(), profiles_[i].on.end()), have;
            for (const ModRow& r : mods_)
                if (r.mod.enabled) have.insert(r.mod.name);
            if (want == have) active = i;
        }
        applyProfile((active + 1) % static_cast<int>(profiles_.size()), t);
        if (view_ == View::Profiles) buildProfiles();
        return;
    }
    if (!isOpen_) return;
    // The tabs: Mods, Profiles, Luz.
    if ((k == Key::TabPrev || k == Key::TabNext) && view_ != View::Safe && !capturing_) {
        static const View tabs[] = {View::Mods, View::Profiles, View::Luz};
        int cur = view_ == View::Profiles ? 1 : view_ == View::Luz ? 2 : 0;
        int next = (cur + (k == Key::TabNext ? 1 : 2)) % 3;
        if (view_ == View::ModSettings) next = k == Key::TabNext ? 1 : 2;
        showView(tabs[next], t, k == Key::TabNext ? 1 : -1);
        return;
    }
    if (view_ == View::Mods) {
        ModRow* r = currentMod();
        switch (k) {
        case Key::Up: moveSel(-1); break;
        case Key::Down: moveSel(1); break;
        case Key::Right:
            if (r && r->hasManifest && !r->manifest.pages.empty()) {
                showView(View::ModSettings, t, 1);
                buildSettings(r->manifest, settingsPath(r->manifest, r->mod.dir), r->mod.name);
                setSel_ = 0;
                while (setSel_ < static_cast<int>(rows_.size()) && !selectable(rows_[setSel_])) setSel_++;
            }
            break;
        case Key::Back: want_ = false; break;
        case Key::Switch:
            if (r) {
                switchMod(*r, !r->mod.enabled, t);
                findConflicts();
            }
            break;
        default: break;
        }
        return;
    }
    if (setSel_ >= static_cast<int>(rows_.size())) {
        if (k == Key::Back) view_ == View::ModSettings ? showView(View::Mods, t, -1) : void(want_ = false);
        return;
    }
    SetRow& r = rows_[setSel_];
    if (k == Key::Capture) {
        capturing_ = false;
        if (vk == VK_ESCAPE || vk == VK_BACK || vk == VK_GAMEPAD_B || vk == 0 || !r.item) return;
        const std::string before = r.value;
        r.value = keyValue(*rowsManifest_, vk);
        if (r.value != before) write(r, before, t);
        return;
    }
    switch (k) {
    case Key::Up: moveSel(-1); return;
    case Key::Down: moveSel(1); return;
    case Key::Back:
        if (view_ == View::ModSettings) showView(View::Mods, t, -1);
        else if (view_ == View::Safe) {
            safe_.clear();
            showView(View::Mods, t, -1);
        } else want_ = false;
        return;
    default: break;
    }
    if (view_ == View::Profiles) {
        if (k == Key::Switch && r.index >= 0) {
            applyProfile(r.index, t);
        } else if (k == Key::Switch) {
            static const wchar_t* names[] = {L"Story", L"Chaos", L"Cruise", L"Showcase"};
            std::wstring name;
            for (const wchar_t* n : names) {
                bool used = false;
                for (const Profile& p : profiles_) used |= _wcsicmp(p.name.c_str(), n) == 0;
                if (!used) {
                    name = n;
                    break;
                }
            }
            for (int i = static_cast<int>(profiles_.size()) + 1; name.empty(); i++) {
                std::wstring n = (lang_ == "de" ? L"Profil " : L"Profile ") + std::to_wstring(i);
                bool used = false;
                for (const Profile& p : profiles_) used |= _wcsicmp(p.name.c_str(), n.c_str()) == 0;
                if (!used) name = n;
            }
            Profile p;
            p.name = name;
            for (const ModRow& m : mods_)
                if (m.mod.enabled) p.on.push_back(m.mod.name);
            profiles_.push_back(p);
            const bool ok = saveProfiles(luzDir_ + L"\\profiles.txt", profiles_);
            buildProfiles();
            setSel_ = static_cast<int>(profiles_.size()) - 1;
            status_ = ok ? tr(L"Profile saved") : tr(L"Could not save profiles.txt");
            statusColor_ = ok ? green() : red();
        } else if (k == Key::Delete && r.index >= 0) {
            if (deleteArmed_ != r.index) {
                deleteArmed_ = r.index;
                status_ = tr(L"Press again to delete it");
                statusColor_ = amber();
                return;
            }
            profiles_.erase(profiles_.begin() + r.index);
            saveProfiles(luzDir_ + L"\\profiles.txt", profiles_);
            buildProfiles();
            setSel_ = std::min(setSel_, static_cast<int>(rows_.size()) - 1);
            deleteArmed_ = -1;
            status_ = tr(L"Profile deleted");
            statusColor_ = green();
        }
        return;
    }
    if (view_ == View::Safe) {
        if (k != Key::Switch) return;
        if (r.index == 0) undoCrashed(t);
        safe_.clear();
        showView(View::Mods, t, -1);
        return;
    }
    if (!r.item) return;
    switch (k) {
    case Key::Left: change(r, -1, t); break;
    case Key::Right: change(r, 1, t); break;
    case Key::Switch:
        if (r.item->type == SettingType::Key) capturing_ = true;
        else change(r, 0, t);
        break;
    default: break;
    }
}

void Screen::tick(double t) {
    if (want_ && !isOpen_) openNow(t);
    else if (!want_ && isOpen_) {
        isOpen_ = false;
        capturing_ = false;
    }
    if (resumeToast_) {
        resumeToast_ = false;
        toast(tr(L"CHANGES APPLIED"), tr(L"The plugins were reloaded"), t);
    }
    if (pending_) {
        pending_ = false;
        std::vector<std::pair<Key, int>> keys;
        {
            std::lock_guard<std::mutex> lock(keysLock_);
            keys.swap(keys_);
        }
        for (auto& [k, vk] : keys) onKey(k, vk, t);
    }
    // Apply: a plugin switched, or a setting a plugin reads when it loads.
    if (reloadAt_ >= 0 && t >= reloadAt_ && !capturing_ && gameInFront()) {
        reloadAt_ = -1;
        reloadNow(t);
    }
    if (insertDownAt_ >= 0 && t - insertDownAt_ > 0.15) {
        sendKey(VK_INSERT, true);
        insertDownAt_ = -1;
    }
    // Still here a while after asking: ViceHook did not reload (no focus, or an older one).
    if (reloadSentAt_ >= 0 && t - reloadSentAt_ > 3) {
        reloadSentAt_ = -1;
        DeleteFileW((luzDir_ + L"\\resume.txt").c_str());
        status_ = tr(L"Could not reload the plugins: press Insert");
        statusColor_ = red();
        toast(L"LUZ", status_, t);
    }
}

// ---- Drawing helpers --------------------------------------------------------------------------------------------

IDWriteTextLayout* Screen::layout(Gfx& g, const std::wstring& s, const Font& f) {
    wchar_t k[160];
    swprintf_s(k, L"\x1F%s/%d/%d/%.2f/%.2f/%.2f/%d", f.family, f.weight, f.stretch, f.size, f.spacing, f.maxWidth,
               f.wrap ? 1 : 0);
    std::wstring key = s + k;
    auto it = layouts_.find(key);
    if (it != layouts_.end()) return it->second.Get();
    if (layouts_.size() > 800) layouts_.clear();
    ComPtr<IDWriteTextLayout> l = layoutText(g, s, f);
    IDWriteTextLayout* raw = l.Get();
    layouts_[key] = std::move(l);
    return raw;
}

D2D1_SIZE_F Screen::size(Gfx& g, const std::wstring& s, const Font& f) {
    IDWriteTextLayout* l = layout(g, s, f);
    DWRITE_TEXT_METRICS m{};
    if (!l || FAILED(l->GetMetrics(&m))) return {0, 0};
    return {std::max(0.f, m.widthIncludingTrailingWhitespace - f.spacing), m.height};
}

ID2D1SolidColorBrush* Screen::solid(D2D1_COLOR_F c) {
    brush_->SetColor(c);
    return brush_.Get();
}

void Screen::text(Gfx& g, const std::wstring& s, const Font& f, float x, float y, D2D1_COLOR_F c, int align) {
    if (s.empty() || c.a <= 0.003f) return;
    IDWriteTextLayout* l = layout(g, s, f);
    if (!l) return;
    if (align) {
        float w = size(g, s, f).width;
        x -= align == 2 ? w : w / 2;
    }
    g.dc->DrawTextLayout(D2D1::Point2F(x, y), l, solid(c), D2D1_DRAW_TEXT_OPTIONS_NONE);
}

void Screen::textMid(Gfx& g, const std::wstring& s, const Font& f, float x, float cy, D2D1_COLOR_F c, int align) {
    text(g, s, f, x, cy - size(g, s, f).height / 2, c, align);
}

void Screen::toggle(Gfx& g, float right, float cy, float knob, bool onLight, float s) {
    ID2D1DeviceContext* dc = g.dc;
    const float w = 64 * s, h = 36 * s, x = right - w, y = cy - h / 2;
    switchGlow_.draw(dc, x, y, knob * (onLight ? 0.55f : 0.9f), 0);
    const D2D1_ROUNDED_RECT track = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), h / 2, h / 2);
    dc->FillRoundedRectangle(track, solid(onLight ? ink(0.16f) : white(0.16f)));
    if (knob > 0.003f) dc->FillRoundedRectangle(track, solid(rgba(kPink.r, kPink.g, kPink.b, knob)));
    const float r = 14 * s, kx = x + h / 2 + knob * (w - h);
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy + 1.5f * s), r + 0.5f * s, r + 0.5f * s),
                    solid(D2D1::ColorF(0, 0, 0, 0.22f)));
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy), r, r), solid(white()));
}

float Screen::chip(Gfx& g, const std::wstring& label, float right, float cy, int style, float s, double t) {
    const Font f = font(L"Bahnschrift", 19 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0.5f * s);
    const float tw = size(g, label, f).width;
    const float h = (style == 3 ? 34 : 40) * s, w = std::max(h, tw + 2 * (style == 3 ? 10 : 14) * s);
    const D2D1_ROUNDED_RECT r = D2D1::RoundedRect(D2D1::RectF(right - w, cy - h / 2, right, cy + h / 2), 8 * s, 8 * s);
    D2D1_COLOR_F fill, line, txt;
    switch (style) {
    case 1: fill = ink(0.06f); line = ink(0.25f); txt = ink(); break;
    case 2: {
        float pulse = 0.75f + 0.25f * static_cast<float>(std::sin(t * 6));
        fill = rgba(kPink.r, kPink.g, kPink.b, pulse);
        line = rgba(255, 160, 210, 1);
        txt = white();
        break;
    }
    case 3: fill = white(); line = white(0); txt = ink(); break;
    case 4: fill = amber(0.16f); line = amber(0.9f); txt = amber(); break;
    case 5: fill = rgba(255, 170, 60, 0.22f); line = rgba(205, 120, 0); txt = rgba(150, 82, 0); break;
    default: fill = white(0.10f); line = white(0.28f); txt = white(); break;
    }
    g.dc->FillRoundedRectangle(r, solid(fill));
    if (line.a > 0) g.dc->DrawRoundedRectangle(r, solid(line), std::max(1.f, 1.2f * s));
    textMid(g, label, f, right - w / 2, cy, txt, 1);
    return w;
}

void Screen::prepare(Gfx& g, float h) {
    const float s = h / 1440.f;
    const float cardH = h - 2 * kMargin * s;
    if (std::fabs(s - s_) < 0.0005f && brush_ && std::fabs(cardH - shadowH_) < 1) return;
    drop();
    s_ = s;
    shadowH_ = cardH;
    ID2D1DeviceContext* dc = g.dc;
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    dc->CreateSolidColorBrush(white(), &brush_);

    auto linear = [&](std::initializer_list<D2D1_GRADIENT_STOP> stops, ComPtr<ID2D1LinearGradientBrush>& out) {
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops.begin(), static_cast<UINT32>(stops.size()), &c);
        dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, 0}, {1, 0}), c.Get(), &out);
    };
    // The card: night blue, a little lighter at the top.
    linear({{0, rgba(44, 39, 72, 0.95f)}, {1, rgba(26, 23, 44, 0.965f)}}, card_);
    // The chosen row: white that fades towards the right.
    linear({{0, white(1)}, {0.55f, white(0.97f)}, {1, white(0.66f)}}, highlight_);
    linear({{0, rgba(kPink.r, kPink.g, kPink.b, 1)}, {0.6f, rgba(kPink.r, kPink.g, kPink.b, 0.35f)},
            {1, rgba(kPink.r, kPink.g, kPink.b, 0)}},
           underline_);
    // Where the list runs on past its edges, it fades into the card.
    linear({{0, rgba(40, 35, 65, 0.97f)}, {1, rgba(40, 35, 65, 0)}}, fadeTop_);
    linear({{0, rgba(29, 26, 48, 0)}, {1, rgba(29, 26, 48, 0.97f)}}, fadeBottom_);
    {
        // The neon sign's light on the card, from the top left.
        D2D1_GRADIENT_STOP stops[] = {{0, rgba(kPink.r, kPink.g, kPink.b, 0.20f)},
                                      {0.5f, rgba(kPink.r, kPink.g, kPink.b, 0.06f)},
                                      {1, rgba(kPink.r, kPink.g, kPink.b, 0)}};
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops, 3, &c);
        dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1), c.Get(), &glow_);
    }

    Font logo = font(L"Segoe Script", 92 * s, DWRITE_FONT_WEIGHT_BOLD);
    bakeText(g, L"luz", logo, Glow{kPink, 0.9f, s}, logo_, 1, -14 * s);
    bakeBeam(g, kCardW * s, cardH, 36 * s, Rgb{0, 0, 0}, 0.55f, shadow_);
    for (int i = 0; i < 5; i++) bakeBeam(g, 46 * s, 46 * s, 11 * s, kPalette[i], 0.95f, chipGlow_[i]);
    bakeBeam(g, 64 * s, 36 * s, 9 * s, kPink, 0.75f, switchGlow_);
}

// ---- Paint ------------------------------------------------------------------------------------------------------

void Screen::paint(Gfx& g, float w, float h, double t) {
    const double dt = std::min(0.1, std::max(0.0, t - last_));
    last_ = t;
    amount_ = clamp01(amount_ + (want_ ? dt / 0.28 : -dt / 0.2));
    prepare(g, h);
    if (amount_ > 0) paintCard(g, w, h, t, dt);
    paintToast(g, w, t);
}

void Screen::paintToast(Gfx& g, float w, double t) {
    const double age = t - toastAt_;
    if (age < 0 || age > 3.2 || toastTitle_.empty()) return;
    const float a = clamp01(age / 0.2) * clamp01((3.2 - age) / 0.5) * (1 - amount_);
    if (a <= 0.003f) return;
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const Font titleF = heading(26, s), subF = font(kUi, 20 * s);
    const float tw = std::max(size(g, toastTitle_, titleF).width, size(g, toastSub_, subF).width);
    const float bw = tw + 96 * s, bh = toastSub_.empty() ? 68 * s : 92 * s;
    const float x = w - kMargin * s - bw + (1 - easeOut(clamp01(age / 0.3))) * 40 * s, y = kMargin * s;
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), a),
                  nullptr);
    const D2D1_ROUNDED_RECT box = D2D1::RoundedRect(D2D1::RectF(x, y, x + bw, y + bh), 20 * s, 20 * s);
    card_->SetStartPoint({0, y});
    card_->SetEndPoint({0, y + bh});
    dc->FillRoundedRectangle(box, card_.Get());
    dc->DrawRoundedRectangle(box, solid(white(0.10f)), 1.5f * s);
    // Luz's light: a pink dot that glows.
    const float dx = x + 34 * s, dy = y + bh / 2;
    chipGlow_[0].draw(dc, dx - 23 * s, dy - 23 * s, 0.8f, 0);
    dc->FillEllipse(D2D1::Ellipse({dx, dy}, 7 * s, 7 * s), solid(rgba(kPink.r, kPink.g, kPink.b)));
    if (toastSub_.empty()) {
        textMid(g, toastTitle_, titleF, x + 62 * s, dy, white());
    } else {
        textMid(g, toastTitle_, titleF, x + 62 * s, y + 32 * s, white());
        textMid(g, toastSub_, subF, x + 62 * s, y + 63 * s, white(0.7f));
    }
    dc->PopLayer();
}

void Screen::paintCard(Gfx& g, float w, float h, double t, double dt) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float e = easeOut(amount_);
    const float pad = kPad * s;
    const float cardX = w - (kMargin + kCardW) * s + (1 - e) * 70 * s, cardY = kMargin * s;
    const float cardR = cardX + kCardW * s, cardB = h - kMargin * s;
    const float x0 = cardX + pad, x1 = cardR - pad;
    const double since = t - openedAt_;

    D2D1_MATRIX_3X2_F base;
    dc->GetTransform(&base);
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), e),
                  nullptr);

    // The card.
    shadow_.draw(dc, cardX, cardY + 18 * s, 1, 0);
    const D2D1_ROUNDED_RECT card = D2D1::RoundedRect(D2D1::RectF(cardX, cardY, cardR, cardB), kRadius * s, kRadius * s);
    card_->SetStartPoint({0, cardY});
    card_->SetEndPoint({0, cardB});
    dc->FillRoundedRectangle(card, card_.Get());
    glow_->SetCenter({cardX + 150 * s, cardY + 70 * s});
    glow_->SetRadiusX(560 * s);
    glow_->SetRadiusY(420 * s);
    dc->FillRoundedRectangle(card, glow_.Get());
    dc->DrawRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(cardX + 0.75f * s, cardY + 0.75f * s, cardR - 0.75f * s, cardB - 0.75f * s),
                          kRadius * s, kRadius * s),
        solid(white(0.08f)), 1.5f * s);

    // The sign, and how many mods are lit.
    logo_.draw(dc, cardX + 28 * s, cardY + 6 * s, ignite(since - 0.08), 1);
    int lit = static_cast<int>(locked_.size()), total = static_cast<int>(mods_.size() + locked_.size());
    for (const auto& m : mods_) lit += m.mod.enabled;
    const Font countF = font(L"Bahnschrift", 21 * s, DWRITE_FONT_WEIGHT_SEMI_LIGHT, DWRITE_FONT_STRETCH_NORMAL, 3 * s);
    textMid(g, std::to_wstring(lit) + tr(L" OF ") + std::to_wstring(total) + tr(L" ON"), countF, x1, cardY + 84 * s,
            white(0.55f), 2);

    // The page: it slides in from the side it was entered from.
    const float pe = easeOut(clamp01((t - pageAt_) / 0.24));
    dc->SetTransform(D2D1::Matrix3x2F::Translation((1 - pe) * 40 * s * pageDir_, 0) * base);
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), pe),
                  nullptr);

    const bool mods = view_ == View::Mods;
    ModRow* cur = currentMod();
    const float titleCy = cardY + kTitleY * s;
    if (view_ == View::ModSettings && cur) {
        ID2D1SolidColorBrush* b = solid(white(0.6f));
        const float cx = x0 + 5 * s;
        dc->DrawLine({cx + 7 * s, titleCy - 11 * s}, {cx, titleCy}, b, 3 * s);
        dc->DrawLine({cx, titleCy}, {cx + 7 * s, titleCy + 11 * s}, b, 3 * s);
        textMid(g, upper(cur->name), heading(34, s), x0 + 28 * s, titleCy, white());
        if (!cur->manifest.settingsFile.empty()) {
            std::wstring file = wide(cur->manifest.settingsFile);
            file = file.substr(file.find_last_of(L"\\/") == std::wstring::npos ? 0 : file.find_last_of(L"\\/") + 1);
            textMid(g, file, font(kUi, 20 * s), x1, titleCy, white(0.45f), 2);
        }
    } else if (view_ == View::Safe) {
        textMid(g, tr(L"SAFE START"), heading(34, s), x0, titleCy, amber());
    } else {
        // The tabs.
        const wchar_t* names[] = {L"MODS", L"PROFILES", L"LUZ"};
        const int active = view_ == View::Profiles ? 1 : view_ == View::Luz ? 2 : 0;
        float tx = x0;
        for (int i = 0; i < 3; i++) {
            const std::wstring n = tr(names[i]);
            const Font f = heading(34, s);
            const float tw = size(g, n, f).width;
            textMid(g, n, f, tx, titleCy, i == active ? white() : white(0.32f));
            if (i == active) {
                underline_->SetStartPoint({tx, 0});
                underline_->SetEndPoint({tx + tw * 1.6f, 0});
                dc->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(tx, titleCy + 22 * s, tx + tw, titleCy + 25.5f * s), 2 * s, 2 * s),
                    underline_.Get());
            }
            tx += tw + 30 * s;
        }
        const float cw = chip(g, L"9", x1, titleCy, 0, s, t);
        chip(g, L"7", x1 - cw - 8 * s, titleCy, 0, s, t);
    }

    // The list.
    const float top = cardY + kListY * s, bottom = cardB - (kFootH + kDetailH) * s;
    struct Geo {
        float y, h;
    };
    std::vector<Geo> geo;
    float total_h = 0;
    int selIdx = -1;
    if (mods) {
        for (size_t i = 0; i < mods_.size(); i++) {
            geo.push_back({total_h, kModRowH * s});
            total_h += kModRowH * s;
        }
        selIdx = mods_.empty() ? -1 : sel_;
    } else {
        for (size_t i = 0; i < rows_.size(); i++) {
            float rh = (rows_[i].header ? kHeadRowH : rows_[i].action ? kModRowH : kSetRowH) * s;
            geo.push_back({total_h, rh});
            total_h += rh;
        }
        selIdx = setSel_ < static_cast<int>(rows_.size()) && selectable(rows_[setSel_]) ? setSel_ : -1;
    }
    const float view = bottom - top;
    float want = 0;
    if (selIdx >= 0 && total_h > view) {
        const Geo& sg = geo[selIdx];
        // Keep the chosen row in view, with the header above it when it is the first of a section.
        float above = !mods && selIdx > 0 && rows_[selIdx - 1].header ? geo[selIdx - 1].h : 0;
        want = std::clamp(scroll_, sg.y + sg.h + 0.6f * kSetRowH * s - view, sg.y - above - 0.6f * kSetRowH * s);
        want = std::clamp(want, 0.f, total_h - view);
    }
    scroll_ = approach(scroll_, want, dt, 16);

    dc->PushAxisAlignedClip(D2D1::RectF(cardX, top - 4 * s, cardR, bottom), D2D1_ANTIALIAS_MODE_ALIASED);
    if (selIdx >= 0) {
        const float ty = top + geo[selIdx].y - scroll_, th = geo[selIdx].h;
        if (hlY_ < 0) hlY_ = ty, hlH_ = th;
        hlY_ = approach(hlY_, ty, dt, 22);
        hlH_ = approach(hlH_, th, dt, 22);
        highlight_->SetStartPoint({cardX + 18 * s, 0});
        highlight_->SetEndPoint({cardR - 18 * s, 0});
        dc->FillRoundedRectangle(
            D2D1::RoundedRect(D2D1::RectF(cardX + 18 * s, hlY_ + 3 * s, cardR - 18 * s, hlY_ + hlH_ - 3 * s), 13 * s,
                              13 * s),
            highlight_.Get());
    }
    auto onLightAt = [&](float y, float rh) { return selIdx >= 0 && std::fabs(hlY_ - y) < rh * 0.5f; };

    const Font nameF = font(kUiDisplay, 28 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0, 420 * s);
    const Font subF = font(kUi, 20 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 470 * s);
    const Font letterF = font(L"Bahnschrift", 24 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    // A row's coloured chip with a letter, lit by K (0..1).
    auto letterChip = [&](float cx, float cy, int color, float k, bool hl, const std::wstring& letter, double delay) {
        const float cs = 46 * s, ctop = cy - cs / 2;
        const Rgb c = kPalette[color];
        chipGlow_[color].draw(dc, cx, ctop, k * (hl ? 0.6f : 1.f) * ignite(since - delay), 0);
        const D2D1_COLOR_F chipC = rgba(c.r * k + 88 * (1 - k), c.g * k + 82 * (1 - k), c.b * k + 118 * (1 - k));
        dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx, ctop, cx + cs, ctop + cs), 13 * s, 13 * s),
                                 solid(chipC));
        textMid(g, letter, letterF, cx + cs / 2, cy, white(0.95f), 1);
        return cs;
    };

    if (mods) {
        if (mods_.empty()) textMid(g, tr(L"No mods beside Luz.asi yet"), font(kUi, 26 * s), x0, top + 40 * s, white(0.55f));
        for (size_t i = 0; i < mods_.size(); i++) {
            ModRow& r = mods_[i];
            r.knob = approach(r.knob, r.mod.enabled ? 1.f : 0.f, dt, 18);
            const float y = top + geo[i].y - scroll_, rh = geo[i].h, cy = y + rh / 2;
            if (y > bottom || y + rh < top) continue;
            const bool hl = onLightAt(y, rh);
            const float cs = letterChip(x0, cy, r.color, r.knob, hl, upper(r.name.substr(0, 1)), 0.15 + 0.05 * i);
            const float tx = x0 + cs + 20 * s;
            textMid(g, r.name, nameF, tx, cy - 13 * s, hl ? ink() : white());
            const auto* clash = r.mod.enabled ? conflictOf(r.mod.name, "") : nullptr;
            if (clash) {
                std::wstring k = wide(vkLabel(clash->first.vk));
                textMid(g, tr(L"Key conflict: ") + k + L"  ·  " + clash->second.owner, subF, tx, cy + 16 * s,
                        hl ? rgba(190, 110, 0) : amber());
            } else {
                textMid(g, r.sub, subF, tx, cy + 16 * s, hl ? ink(0.6f) : white(0.5f));
            }
            toggle(g, x1, cy, r.knob, hl, s);
            if (!r.manifest.pages.empty()) {
                ID2D1SolidColorBrush* b = solid(hl ? ink(0.45f) : white(0.4f));
                const float ax = x1 - 64 * s - 26 * s;
                dc->DrawLine({ax, cy - 8 * s}, {ax + 7 * s, cy}, b, 2.5f * s);
                dc->DrawLine({ax + 7 * s, cy}, {ax, cy + 8 * s}, b, 2.5f * s);
            }
            if (i + 1 < mods_.size() && !hl && !onLightAt(y + rh, rh))
                dc->DrawLine({x0, y + rh}, {x1, y + rh}, solid(white(0.07f)), std::max(1.f, s));
        }
    } else {
        const Font labelF = font(kUi, 27 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 380 * s);
        const Font valueF = font(kUi, 25 * s);
        const Font dimF = font(kUi, 22 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0);
        // The profile that matches the mods that are on now.
        std::set<std::wstring> have;
        for (const ModRow& m : mods_)
            if (m.mod.enabled) have.insert(m.mod.name);
        for (size_t i = 0; i < rows_.size(); i++) {
            SetRow& r = rows_[i];
            const float y = top + geo[i].y - scroll_, rh = geo[i].h, cy = y + rh / 2;
            if (y > bottom || y + rh < top) continue;
            if (r.header) {
                text(g, r.title, heading(27, s), x0, y + rh - 40 * s, view_ == View::Safe ? amber() : white(0.92f));
                continue;
            }
            const bool hl = onLightAt(y, rh);
            const D2D1_COLOR_F fg = hl ? ink() : white(), dim = hl ? ink(0.55f) : white(0.55f);
            if (r.action) {
                bool isActive = false;
                int color = 0;
                std::wstring letter = L"+";
                float k = 0.35f;
                if (view_ == View::Profiles && r.index >= 0) {
                    const Profile& p = profiles_[r.index];
                    isActive = std::set<std::wstring>(p.on.begin(), p.on.end()) == have;
                    color = (r.index + 1) % 5;
                    letter = upper(p.name.substr(0, 1));
                    k = isActive ? 1.f : 0.25f;
                } else if (view_ == View::Safe) {
                    color = r.index == 0 ? 2 : 1;
                    letter = r.index == 0 ? L"←" : L"✓";
                    k = 1;
                }
                const float cs = letterChip(x0, cy, color, k, hl, letter, 0.1);
                const float tx = x0 + cs + 20 * s;
                Font wideName = nameF;
                wideName.maxWidth = x1 - tx - (isActive ? 110 : 0) * s;
                textMid(g, r.title, wideName, tx, cy - 13 * s, fg);
                textMid(g, r.sub, subF, tx, cy + 16 * s, hl ? ink(0.6f) : white(0.5f));
                if (isActive) chip(g, tr(L"ACTIVE"), x1, cy, hl ? 1 : 0, s, t);
                continue;
            }
            if (!r.item) {  // a line of text (safe start: what was changed)
                textMid(g, r.title, dimF, x0, cy, white(0.75f));
                continue;
            }
            const Setting& it = *r.item;
            const Manifest& m = *rowsManifest_;
            if (it.type == SettingType::Info) {
                textMid(g, trm(m, it.label), dimF, x0, cy, white(0.5f));
                continue;
            }
            textMid(g, trm(m, it.label), labelF, x0 + 4 * s, cy, fg);
            switch (it.type) {
            case SettingType::Toggle: {
                r.knob = approach(r.knob, r.value == it.on ? 1.f : 0.f, dt, 18);
                toggle(g, x1, cy, r.knob, hl, s);
                textMid(g, tr(r.value == it.on ? L"On" : L"Off"), valueF, x1 - 64 * s - 18 * s, cy, dim, 2);
                break;
            }
            case SettingType::Choice: {
                const int n = static_cast<int>(it.options.size());
                const int ci = choiceIndex(it, r.value);
                ID2D1SolidColorBrush* b = solid(withA(fg, 0.8f));
                const float ar = x1 - 4 * s, al = x1 - 40 * s;
                dc->DrawLine({ar - 7 * s, cy - 10 * s}, {ar, cy}, b, 2.5f * s);
                dc->DrawLine({ar, cy}, {ar - 7 * s, cy + 10 * s}, b, 2.5f * s);
                dc->DrawLine({al, cy - 10 * s}, {al - 7 * s, cy}, b, 2.5f * s);
                dc->DrawLine({al - 7 * s, cy}, {al, cy + 10 * s}, b, 2.5f * s);
                std::wstring count = std::to_wstring(ci + 1) + L" / " + std::to_wstring(n);
                const float countR = x1 - 64 * s;
                const Font smallF = font(kUi, 22 * s);
                textMid(g, ci >= 0 ? count : L"?", smallF, countR, cy, dim, 2);
                const float vw = size(g, count, smallF).width;
                textMid(g, ci >= 0 ? trm(m, it.options[ci].label) : wide(r.value), valueF, countR - vw - 18 * s, cy, fg, 2);
                break;
            }
            case SettingType::Slider: {
                const double v = atof(r.value.c_str());
                r.shown = approach(r.shown, clamp01((v - it.min) / (it.max - it.min)), dt, 20);
                const float tr_ = x1 - 104 * s, tw = 210 * s, tl = tr_ - tw, th = 6 * s;
                dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, tr_, cy + th / 2), th / 2, th / 2),
                                         solid(hl ? ink(0.15f) : white(0.2f)));
                const float fx = tl + tw * r.shown;
                dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, fx, cy + th / 2), th / 2, th / 2),
                                         solid(rgba(kPink.r, kPink.g, kPink.b)));
                const float kr = 12 * s;
                dc->FillEllipse(D2D1::Ellipse({fx, cy + 1.5f * s}, kr + 0.5f * s, kr + 0.5f * s),
                                solid(D2D1::ColorF(0, 0, 0, 0.22f)));
                dc->FillEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(white()));
                if (hl) dc->DrawEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(ink(0.18f)), std::max(1.f, s));
                long idx = std::lround((v - it.min) / it.step);
                std::wstring label;
                if (idx >= 0 && idx < static_cast<long>(it.labels.size())) {
                    label = trm(m, it.labels[idx]);
                } else {
                    char b2[64];
                    snprintf(b2, sizeof(b2), it.format.empty() ? "%g" : it.format.c_str(), v);
                    label = wide(b2);
                }
                textMid(g, label, valueF, x1, cy, fg, 2);
                break;
            }
            case SettingType::Key: {
                const bool hot = capturing_ && static_cast<int>(i) == setSel_;
                const int vk = keyVk(m, r.value);
                std::wstring label = hot ? tr(L"PRESS A KEY") : vk ? wide(vkLabel(vk)) : tr(L"NONE");
                const bool clash = !hot && conflictOf(rowsMod_, it.setting) != nullptr;
                chip(g, label, x1, cy, hot ? 2 : clash ? (hl ? 5 : 4) : hl ? 1 : 0, s, t);
                break;
            }
            default: break;
            }
            if (i + 1 < rows_.size() && !rows_[i + 1].header && !hl && !onLightAt(y + rh, rh))
                dc->DrawLine({x0, y + rh}, {x1, y + rh}, solid(white(0.07f)), std::max(1.f, s));
        }
    }
    if (scroll_ > 1) {
        fadeTop_->SetStartPoint({0, top - 4 * s});
        fadeTop_->SetEndPoint({0, top + 34 * s});
        dc->FillRectangle(D2D1::RectF(cardX + 1, top - 4 * s, cardR - 1, top + 34 * s), fadeTop_.Get());
    }
    if (total_h - scroll_ > view + 1) {
        fadeBottom_->SetStartPoint({0, bottom - 48 * s});
        fadeBottom_->SetEndPoint({0, bottom});
        dc->FillRectangle(D2D1::RectF(cardX + 1, bottom - 48 * s, cardR - 1, bottom), fadeBottom_.Get());
    }
    dc->PopAxisAlignedClip();

    // What the chosen row is.
    const float dy = bottom;
    dc->DrawLine({x0, dy}, {x1, dy}, solid(white(0.08f)), std::max(1.f, s));
    std::wstring title, meta, body, status = status_;
    D2D1_COLOR_F statusC = statusColor_;
    auto clashText = [&](const std::pair<KeyUse, KeyUse>& c) {
        return wide(vkLabel(c.first.vk)) + tr(L" is also: ") + c.second.owner + L"  ·  " + c.second.what;
    };
    if (mods && cur) {
        title = upper(cur->name);
        meta = cur->meta;
        body = !cur->desc.empty() ? cur->desc
                                  : tr(L"No description yet: a .luz.json manifest beside it can describe it and its settings.");
        if (!cur->error.empty()) {
            status = cur->error;
            statusC = red();
        } else if (cur->mod.enabled != cur->startedOn) {
            const bool on = cur->mod.enabled;
            statusC = amber();
            if (cur->mod.kind == ModKind::HookPlugin)
                status = live_ ? tr(on ? L"Switching on now…" : L"Switching off now…")
                               : tr(on ? L"Switched on: press Insert to load it" : L"Switched off: press Insert to unload it");
            else
                status = tr(on ? L"Loads at the next game start" : L"Unloads at the next game start");
        } else if (const auto* c = cur->mod.enabled ? conflictOf(cur->mod.name, "") : nullptr) {
            status = clashText(*c);
            statusC = amber();
        }
    } else if ((view_ == View::ModSettings || view_ == View::Luz) && rowsManifest_ && selIdx >= 0 && rows_[selIdx].item) {
        const Setting& it = *rows_[selIdx].item;
        const Manifest& m = *rowsManifest_;
        title = upper(trm(m, it.label));
        std::wstring file = wide(m.settingsFile);
        file = file.substr(file.find_last_of(L"\\/") == std::wstring::npos ? 0 : file.find_last_of(L"\\/") + 1);
        meta = file + L"  ·  " + wide(it.setting);
        body = trm(m, it.help);
        if (capturing_) {
            status = tr(L"Press the key to use. Esc keeps the one it has.");
            statusC = white(0.7f);
        } else if (status.empty() && it.type == SettingType::Key) {
            if (const auto* c = conflictOf(rowsMod_, it.setting)) {
                status = clashText(*c);
                statusC = amber();
            }
        }
    } else if (view_ == View::Profiles && selIdx >= 0) {
        const SetRow& r = rows_[selIdx];
        if (r.index >= 0) {
            const Profile& p = profiles_[r.index];
            title = upper(p.name);
            meta = L"profiles.txt  ·  " + r.sub;
            std::wstring names;
            for (const std::wstring& f : p.on) {
                std::wstring n = f;
                for (const ModRow& m : mods_)
                    if (m.mod.name == f) n = m.name;
                names += (names.empty() ? L"" : L", ") + n;
            }
            body = tr(L"On: ") + (names.empty() ? tr(L"nothing but the hook and Luz") : names);
        } else {
            title = tr(L"NEW PROFILE");
            meta = L"profiles.txt";
            body = tr(L"Saves which mods are on now. Num 5 on a profile switches every mod to it; the profile key does "
                      L"the same from anywhere in the game, without opening Luz.");
        }
    } else if (view_ == View::Safe) {
        title = tr(L"SAFE START");
        meta = L"Luz\\session.txt";
        body = tr(L"Changed in Luz during the last game, which then crashed. If one of them caused it, undo them.");
    }
    if (!title.empty()) {
        text(g, title, heading(28, s), x0, dy + 24 * s, white());
        underline_->SetStartPoint({x0, 0});
        underline_->SetEndPoint({x1, 0});
        dc->FillRectangle(D2D1::RectF(x0, dy + 66 * s, x1, dy + 68 * s), underline_.Get());
        text(g, meta, font(kUi, 19 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0), x0,
             dy + 80 * s, white(0.45f));
        dc->PushAxisAlignedClip(D2D1::RectF(x0, dy + 110 * s, x1, dy + kDetailH * s - 44 * s), D2D1_ANTIALIAS_MODE_ALIASED);
        text(g, body, font(kUi, 23 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0, true), x0,
             dy + 110 * s, white(0.8f));
        dc->PopAxisAlignedClip();
        text(g, status, font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0), x0,
             dy + kDetailH * s - 40 * s, statusC);
    }

    dc->PopLayer();
    dc->SetTransform(base);

    // The keys, at the bottom right.
    struct Hint {
        std::wstring what, key;
    };
    std::vector<Hint> hints;
    const std::wstring openKey = wide(vkLabel(openVk_));
    if (capturing_) {
        hints.push_back({tr(L"KEEP"), L"ESC"});
    } else if (mods) {
        if (cur && !cur->manifest.pages.empty()) hints.push_back({tr(L"SETTINGS"), L"6"});
        if (cur) hints.push_back({tr(L"SWITCH"), L"5"});
        hints.push_back({tr(L"CLOSE"), openKey});
    } else if (view_ == View::Profiles) {
        const bool onProfile = selIdx >= 0 && rows_[selIdx].index >= 0;
        hints.push_back({onProfile ? tr(L"APPLY") : tr(L"SAVE"), L"5"});
        if (onProfile) hints.push_back({tr(L"DELETE"), L"DEL"});
        hints.push_back({tr(L"CLOSE"), openKey});
    } else if (view_ == View::Safe) {
        hints.push_back({tr(L"CHOOSE"), L"5"});
    } else {
        hints.push_back({tr(L"CHANGE"), L"4  6"});
        hints.push_back({view_ == View::Luz ? tr(L"CLOSE") : tr(L"BACK"), view_ == View::Luz ? openKey : L"0"});
    }
    const Font hintF = heading(25, s);
    const float fy = cardB - kFootH * s / 2;
    float hx = x1;
    for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
        float cw = chip(g, it->key, hx, fy, 3, s, t);
        float lw = size(g, it->what, hintF).width;
        textMid(g, it->what, hintF, hx - cw - 10 * s, fy, white(), 2);
        hx -= cw + 10 * s + lw + 28 * s;
    }
    // The hook and Luz, always on; left out when the hints need the room.
    std::wstring always = hostName_ + (hostVersion_.empty() ? L"" : L" " + hostVersion_);
    always += L"  ·  Luz " + std::wstring(kLuzVersion);
    const Font alwaysF = font(kUi, 19 * s);
    if (x0 + size(g, always, alwaysF).width + 16 * s < hx) textMid(g, always, alwaysF, x0, fy, white(0.4f));

    dc->PopLayer();
}

}  // namespace luz::ui
