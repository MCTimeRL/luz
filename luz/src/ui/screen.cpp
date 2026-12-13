#include "ui/screen.h"

#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <set>
#include <thread>

#include "core/keys.h"

using Microsoft::WRL::ComPtr;

namespace luz::ui {
namespace {

constexpr const wchar_t* kLuzVersion = L"1.0.0-rc.2";

// How long after the last change Luz has the plugins reloaded, so a run of changes is one reload.
constexpr double kReloadDelay = 0.9;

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

// Luz's own words in German. Anything not here stays English.
const std::map<std::wstring, std::wstring>& german() {
    static const std::map<std::wstring, std::wstring> t = {
        {L"MODS", L"MODS"},
        {L"HISTORY",L"VERLAUF"}, {L"FAVORITE",L"FAVORIT"}, {L"UNSTAR",L"LÖSEN"},
        {L"Added to favorites",L"Als Favorit angeheftet"}, {L"Removed from favorites",L"Favorit gelöst"},
        {L"Could not save favorite",L"Favorit konnte nicht gespeichert werden"},
        {L"No notifications yet",L"Noch keine Meldungen"},
        {L"Welcome back",L"Willkommen zurück"}, {L" active",L" aktiv"}, {L" conflicts",L" Konflikte"},
        {L"Check your keys",L"Tasten prüfen"}, {L"Session history",L"In dieser Sitzung"},
        {L"PROFILES", L"PROFILE"},
        {L"LUZ", L"LUZ"},
        {L"SAFE START", L"SICHERER START"},
        {L" OF ", L" VON "},
        {L" ON", L" AKTIV"},
        {L"Plugin", L"Plugin"},
        {L"Layer mod", L"Layer-Mod"},
        {L"Hook  ·  always on", L"Hook  ·  immer an"},
        {L"Settings", L"Einstellungen"},
        {L"by ", L"von "},
        {L"On", L"An"},
        {L"Off", L"Aus"},
        {L"NONE", L"KEINE"},
        {L"PRESS A KEY", L"TASTE DRÜCKEN"},
        {L"No mods in mods\\Luz yet", L"Noch keine Mods in mods\\Luz"},
        {L"No description yet: a .luz.json manifest in mods\\Luz can describe it and its settings.",
         L"Noch keine Beschreibung: Ein .luz.json-Manifest in mods\\Luz kann sie und ihre Einstellungen beschreiben."},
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
        {L" is also: ", L" ist bereits belegt von "},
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
        {L"Press again to delete it", L"Zum Löschen erneut Entf drücken"},
        {L"Profile saved", L"Profil gesichert"},
        {L"Profile deleted", L"Profil gelöscht"},
        {L"Could not save profiles.txt", L"profiles.txt ließ sich nicht schreiben"},
        {L"PROFILE", L"PROFIL"},
        {L" on, ", L" an, "},
        {L" off", L" aus"},
        {L"Could not apply all changes", L"Nicht alle Änderungen konnten übernommen werden."},
        {L"Already like this", L"Profil ist bereits aktiv"},
        {L"No profiles yet: open Luz, Profiles", L"Noch keine Profile: Luz öffnen, Profile"},
        {L"CHANGES APPLIED", L"ÄNDERUNGEN ÜBERNOMMEN"},
        {L"The plugins were reloaded", L"Die Plugins wurden neu geladen"},
        {L"Could not reload the plugins: press Insert", L"Neuladen fehlgeschlagen. Mit Einfg erneut versuchen."},
        {L"LuzHook always stays on: it loads the plugins", L"LuzHook lädt die Plugins und bleibt immer aktiv."},
        {L"The last game did not close normally", L"Das Spiel wurde unerwartet beendet"},
        {L"Undo these changes", L"Rückgängig machen"},
        {L"switches the mods back, writes the old settings", L"schaltet die Mods zurück, schreibt die alten Werte"},
        {L"Keep them", L"Behalten"},
        {L"and play on as it is", L"und so weiterspielen"},
        {L" switched on", L" eingeschaltet"},
        {L" switched off", L" ausgeschaltet"},
        {L"Changed in Luz during the last game, which then crashed. If one of them caused it, undo them.",
         L"Diese Änderungen waren vor dem Absturz aktiv. Du kannst sie zurücknehmen oder mit denselben Einstellungen weiterspielen."},
        {L"Undone", L"Rückgängig gemacht"},
        {L"TABS", L"TABS"},
        {L"UPDATES", L"UPDATES"},
        {L"Update now (Installer)", L"Jetzt aktualisieren (Installer)"},
        {L"Open Luz Installer", L"Luz Installer öffnen"},
        {L"Manage components, LuzLink & VODKA paths", L"Komponenten, LuzLink & VODKA-Pfade verwalten"},
        {L"Check for updates", L"Nach Updates suchen"},
        {L"Checking for updates…", L"Suche nach Updates …"},
        {L"All installed components are up to date", L"Alle installierten Komponenten sind aktuell"},
        {L"Could not reach update catalog (offline)", L"Update-Katalog nicht erreichbar (offline)"},
        {L"Press 5 to check now", L"Mit 5 jetzt prüfen"},
        {L"AVAILABLE UPDATES", L"VERFÜGBARE UPDATES"},
        {L"INSTALLED", L"INSTALLIERT"},
        {L"Hot-reload in game", L"Hot-Reload im Spiel"},
        {L"Game restart required", L"Spiel-Neustart nötig"},
        {L"Required dependency update", L"Pflicht-Update (Abhängigkeit)"},
        {L"Luz Installer opened…", L"Luz Installer geöffnet …"},
        {L"Luz Installer not installed — opened Releases page", L"Luz Installer nicht installiert — Releases-Seite geöffnet"},
        {L"Could not start Luz Installer", L"Luz Installer konnte nicht gestartet werden"},
        {L"Update available: ", L"Update verfügbar: "},
        {L"  ·  Open Updates tab (9)", L"  ·  Reiter Updates (9) öffnen"},
        {L" available  ·  F3 → Updates", L" verfügbar  ·  F3 → Updates"},
        {L" updates available  ·  F3 → Updates", L" Updates verfügbar  ·  F3 → Updates"},
        {L"INSTALLER", L"INSTALLER"},
        {L"RUN", L"STARTEN"},
    };
    return t;
}

}  // namespace

// ---- Start ------------------------------------------------------------------------------------------------------

Screen::Screen(std::wstring dir, std::wstring host, std::wstring self, std::wstring hostName,
               std::wstring hostVersion)
    : dir_(std::move(dir)), host_(std::move(host)), self_(std::move(self)), hostName_(std::move(hostName)),
      hostVersion_(std::move(hostVersion)) {
    modsDir_ = dir_.substr(0, dir_.find_last_of(L'\\'));
    luzDir_ = dir_ + L"\\settings";
    CreateDirectoryW(luzDir_.c_str(), nullptr);
    using DevFn = BOOL (*)();
    HMODULE hook = GetModuleHandleW(host_.c_str());
    if (auto dev = hook ? reinterpret_cast<DevFn>(GetProcAddress(hook, "isDevMode")) : nullptr) devMode_ = dev() != 0;

    // Luz's own settings, as a manifest, so they are shown and kept like any mod's.
    Manifest& m = luzManifest_;
    m.info.name = "Luz";
    m.settingsFile = "settings\\Luz.ini";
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
                                 "Luz has LuzHook reload the plugins (Luz comes back where it was). Off: they wait "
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
    Page appearance{"Appearance",{}};
    auto design=make(SettingType::Choice,"Design","ui.design",
                     "Automatic follows the game clock. Vice Sunset is used when the clock is unavailable.","auto");
    design.options={{"auto","Automatic"},{"dawn","Dawn"},{"day","Day"},{"sunset","Vice Sunset"},{"dusk","Dusk"},{"night","Night"}};
    appearance.items.push_back(design);
    auto slider=[&](const char* label,const char* key,const char* help,const char* def,int maximum) {
        auto row=make(SettingType::Slider,label,key,help,def);
        row.max=maximum;
        row.step=5;
        row.format="%.0f %%";
        appearance.items.push_back(row);
    };
    slider("Transparency","ui.transparency","How much of the game shows through the list.","20",45);
    slider("Backdrop blur","ui.blur","Blends in the Windows backdrop behind the card when supported. Set to zero to disable.","45",100);
    slider("Neon intensity","ui.neon","Adjusts the glow of the Luz sign.","65",100);
    appearance.items.push_back(make(SettingType::Toggle,"Animations","ui.animations","Animate the card, skyline and messages.","1"));
    appearance.items.push_back(make(SettingType::Toggle,"Reduced motion","ui.reduced","Keep short fades and stop sliding, pulsing and scenery movement.","0"));
    appearance.items.push_back(make(SettingType::Toggle,"Welcome banner","ui.banner","Show active mods and shortcuts once per game session.","1"));
    appearance.items.push_back(make(SettingType::Toggle,"Notification sounds","ui.sound","Play a quiet two-note cue for new notifications.","0"));
    Page updates{"Updates", {}};
    updates.items.push_back(make(SettingType::Toggle, "Check for updates on start", "updates.check",
                                 "Fetches catalog.json once on startup (read-only, no telemetry) to notify you about newer Luz versions.",
                                 "1"));
    updates.items.push_back(make(SettingType::Toggle, "Include pre-releases", "updates.prerelease",
                                 "Also notify about test and release-candidate builds (recommended while in testing).",
                                 "1"));
    m.pages = {general, appearance, keys, updates};
    m.i18n["de"] = {
        {"Updates", "Updates"},
        {"Check for updates on start", "Beim Start nach Updates suchen"},
        {"Fetches catalog.json once on startup (read-only, no telemetry) to notify you about newer Luz versions.",
         "Ruft beim Spielstart einmal catalog.json ab (nur lesend, keine Telemetrie), um neue Luz-Versionen anzuzeigen."},
        {"Include pre-releases", "Vorabversionen einschließen"},
        {"Also notify about test and release-candidate builds (recommended while in testing).",
         "Benachrichtigt auch über Test- und Vorabversionen (während der Testphase empfohlen)."},
        {"General", "Allgemein"},
        {"Appearance","Erscheinungsbild"}, {"Dawn","Morgenrot"}, {"Day","Tag"}, {"Dusk","Abendrot"}, {"Night","Nacht"},
        {"Automatic follows the game clock. Vice Sunset is used when the clock is unavailable.",
         "Automatisch folgt der Spielzeit. Ohne Uhrzeit wird Vice Sunset angezeigt."},
        {"Transparency","Transparenz"}, {"How much of the game shows through the list.","Bestimmt, wie stark die Spielwelt durch die Liste scheint."},
        {"Backdrop blur","Hintergrundunschärfe"},
        {"Blends in the Windows backdrop behind the card when supported. Set to zero to disable.",
         "Mischt den weichgezeichneten Windows-Hintergrund bei, sofern verfügbar. Mit 0 ausschalten."},
        {"Neon intensity","Neonstärke"}, {"Adjusts the glow of the Luz sign.","Regelt das Leuchten des Luz-Schriftzugs."},
        {"Animations","Animationen"}, {"Animate the card, skyline and messages.","Animiert das Menü, die Skyline und Meldungen."},
        {"Reduced motion","Weniger Bewegung"},
        {"Keep short fades and stop sliding, pulsing and scenery movement.","Nur sanftes Ein- und Ausblenden. Die Skyline bleibt ruhig."},
        {"Welcome banner","Startbanner"}, {"Show active mods and shortcuts once per game session.",
         "Zeigt beim Spielstart einmal die Anzahl aktiver Mods und die Menütasten."},
        {"Notification sounds","Hinweistöne"}, {"Play a quiet two-note cue for new notifications.",
         "Spielt bei neuen Meldungen einen leisen Zweiklang."},
        {"Keys", "Tasten"},
        {"Language", "Sprache"},
        {"The language of Luz. Automatic follows Windows.", "Die Sprache von Luz. Automatisch folgt Windows."},
        {"Automatic", "Automatisch"},
        {"Apply at once", "Sofort anwenden"},
        {"Plugins switched, and settings that apply when a plugin loads, take effect at once: Luz has LuzHook reload "
         "the plugins (Luz comes back where it was). Off: they wait until you press Insert.",
         "Geschaltete Plugins und Einstellungen, die beim Laden eines Plugins wirken, gelten sofort: Luz lässt LuzHook "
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

    for (const ModFile& f : scanMods(dir_, modsDir_, host_, self_)) startedOn_[f.name] = f.enabled;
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
    kit_.look.load(ini);
    std::string l = iniGet(ini, "luz.language", "auto");
    if (l == "auto") l = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN ? "de" : "en";
    lang_ = l;
    live_ = iniGet(ini, "luz.live", "1") != "0";
    safeStart_ = iniGet(ini, "luz.safeStart", "1") != "0";
    int open = vkFromName(iniGet(ini, "keys.open", "F3"));
    openVk_ = open ? open : VK_F3;
    profileVk_ = vkFromName(iniGet(ini, "keys.profile", "F7"));
    updateCheckEnabled_ = iniGet(ini, "updates.check", "1") != "0";
    includePrerelease_ = iniGet(ini, "updates.prerelease", "1") != "0";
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

bool Screen::active() { return want_ || amount_ > 0 || notices_.active() || banner_ || startup_; }

void Screen::onDeviceLost() { drop(); }

void Screen::onGameClosed() {
    if (ended_) return;
    ended_ = true;
    endSession(luzDir_ + L"\\session.txt");
}

void Screen::processExit() { onGameClosed(); }

void Screen::onStop() { notices_.stop(); }

void Screen::drop() { kit_.drop(); }

// ---- State ------------------------------------------------------------------------------------------------------

void Screen::rescan() {
    std::wstring selName = sel_ < static_cast<int>(mods_.size()) ? mods_[sel_].mod.name : L"";
    kit_.clearLogos();
    mods_.clear();
    locked_.clear();
    for (ModFile& m : scanMods(dir_, modsDir_, host_, self_)) {
        ModRow r;
        r.mod = m;
        std::wstring mp = manifestPath(m, dir_);
        r.hasManifest = !mp.empty() && readManifest(mp, r.manifest, nullptr);
        // Luz itself, and LuzHook unless it has settings to show (LuzHook.luz.json): counted, not listed.
        if (m.locked && !(r.hasManifest && !r.manifest.pages.empty() && m.name != self_)) {
            locked_.push_back(m);
            continue;
        }
        const ManifestInfo& info = r.manifest.info;
        r.name = r.hasManifest && !info.name.empty() ? wide(info.name) : m.stem();
        r.sub = m.locked ? tr(L"Hook  ·  always on") : m.kind == ModKind::HookPlugin ? tr(L"Plugin") : tr(L"Layer mod");
        r.favorite = iniGet(luzIni(),"favorites."+utf8(m.name),"0")=="1";
        std::wstring file = wide(r.manifest.logo);
        if (file.empty() || file.find_first_of(L"\\/:")!=std::wstring::npos || file==L".." || file==L".")
            file=m.stem()+L".png";
        const std::wstring base = mp.empty() ? dir_ : mp.substr(0,mp.find_last_of(L"\\"));
        r.logo=base+L"\\"+file;
        if (GetFileAttributesW(r.logo.c_str())==INVALID_FILE_ATTRIBUTES) r.logo=m.dir+L"\\"+m.stem()+L".png";
        if (r.hasManifest && !r.manifest.pages.empty()) r.sub += L"  ·  " + tr(L"Settings");
        r.meta = m.name;
        if (r.hasManifest && !info.author.empty()) r.meta += L"  ·  " + tr(L"by ") + wide(info.author);
        r.desc = r.hasManifest ? trm(r.manifest, info.description) : L"";
        unsigned hash=2166136261u;
        for (auto ch : m.name) hash=(hash^towlower(ch))*16777619u;
        r.color=static_cast<int>(hash%5);
        for (size_t j=0; j<r.name.size() && r.monogram.size()<2; ++j) {
            const auto ch=r.name[j];
            if (iswalnum(ch) && (!j || !iswalnum(r.name[j-1]) || (iswupper(ch) && iswlower(r.name[j-1]))))
                r.monogram+=towupper(ch);
        }
        if (r.monogram.empty()) r.monogram=upper(r.name.substr(0,1));
        auto it = startedOn_.find(m.name);
        if (it == startedOn_.end()) it = startedOn_.emplace(m.name, m.enabled).first;
        r.startedOn = it->second;
        r.knob = m.enabled ? 1.f : 0.f;
        if (const auto* upd = updateForMod(m.name)) r.updateVersion = wide(upd->latestVersion);
        mods_.push_back(std::move(r));
    }
    std::stable_partition(mods_.begin(),mods_.end(),[](const ModRow& r){return r.favorite;});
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

// Every key a mod, LuzHook or Luz uses, and the pairs of them that clash.
void Screen::findConflicts() {
    keyUses_.clear();
    conflicts_.clear();
    keyUses_.push_back({VK_INSERT, hostName_, host_, L"Reload plugins", ""});
    if (devMode_) keyUses_.push_back({VK_OEM_3, hostName_, host_, L"Console", ""});
    keyUses_.push_back({openVk_, L"Luz", self_, trm(luzManifest_, "Open Luz"), "keys.open"});
    if (profileVk_) keyUses_.push_back({profileVk_, L"Luz", self_, trm(luzManifest_, "Next profile"), "keys.profile"});
    for (const ModRow& r : mods_) {
        if (!r.mod.enabled || !r.hasManifest) continue;
        const Manifest& m = r.manifest;
        const std::wstring file = settingsPath(m, dir_);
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
            // LuzHook's own keys win over everyone's; it is the other side that has to move.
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

void Screen::favorite(ModRow& row) {
    const bool pin = !row.favorite;
    if (!iniSet(luzIni(),"favorites."+utf8(row.mod.name),pin?"1":"0")) {
        status_=tr(L"Could not save favorite");
        statusTone_=Tone::Error;
        return;
    }
    const auto name=row.name;
    rescan();
    list_.reset();
    status_=tr(pin ? L"Added to favorites" : L"Removed from favorites");
    statusTone_=pin ? Tone::Pin : Tone::Info;
    feed().post(name.c_str(),status_.c_str(),statusTone_,Icon::Star,false);
}

void Screen::buildHistory() {
    rows_.clear();
    rowsManifest_=nullptr;
    history_=Notices::history();
    for (const auto& m : history_) {
        SetRow row;
        row.action=true;
        row.title=m.data.message[0]?m.data.message:m.data.source;
        row.sub = m.data.when;
        if (m.data.message[0]) row.sub += std::wstring(L"  \u00b7  ") + m.data.source;
        if (m.count>1) row.sub+=L"  ×"+std::to_wstring(m.count);
        rows_.push_back(std::move(row));
    }
    if (rows_.empty()) {
        SetRow empty;
        empty.title=tr(L"No notifications yet");
        rows_.push_back(empty);
    }
}

const luz::UpdateItem* Screen::updateForMod(const std::wstring& fileName) const {
    std::string id;
    if (_wcsicmp(fileName.c_str(), host_.c_str()) == 0) id = "luzhook";
    else if (_wcsicmp(fileName.c_str(), self_.c_str()) == 0) id = "luz";
    else if (_wcsicmp(fileName.c_str(), L"LuzMenu.asi") == 0) id = "luzmenu";
    else if (_wcsicmp(fileName.c_str(), L"LuzLink.asi") == 0) id = "luzlink";
    if (id.empty()) return nullptr;
    for (const auto& u : updates_)
        if (u.id == id) return &u;
    return nullptr;
}

void Screen::startUpdateCheck(bool forceToast) {
    if (updateChecking_) return;
    updateChecking_ = true;
    updateCheckFailed_ = false;
    auto job = std::make_shared<UpdateAsync>();
    job->forceToast = forceToast;
    updateJob_ = job;

    const std::wstring modsDir = modsDir_;
    const std::wstring homeDir = dir_;
    const std::string luzVer = utf8(kLuzVersion);
    const std::string hookVer = utf8(hostVersion_);
    const bool pre = includePrerelease_;
    const std::wstring overrideUrl = catalogUrlOverride_;

    std::thread([job, modsDir, homeDir, luzVer, hookVer, pre, overrideUrl]() {
        auto installed = luz::loadInstalledState(modsDir, luzVer, hookVer);
        luz::Catalog cat;
        std::string raw, err;
        bool ok = luz::fetchCatalog(cat, &raw, &err, overrideUrl, 5000);
        if (ok) {
            luz::saveUpdateCache(homeDir, raw);
        } else {
            ok = luz::loadUpdateCache(homeDir, cat);
        }
        std::vector<luz::UpdateItem> ups;
        if (ok) ups = luz::computeAvailableUpdates(cat, installed, pre);
        {
            std::lock_guard<std::mutex> lock(job->lock);
            job->ok = ok;
            job->error = std::move(err);
            job->installed = std::move(installed);
            job->updates = std::move(ups);
        }
        job->done.store(true);
    }).detach();
}

void Screen::pollUpdateCheck(double t) {
    if (!updateJob_ || !updateJob_->done.load()) return;
    auto job = std::move(updateJob_);
    updateChecking_ = false;
    updateChecked_ = true;
    bool forceToast = false;
    {
        std::lock_guard<std::mutex> lock(job->lock);
        updateCheckFailed_ = !job->ok;
        forceToast = job->forceToast;
        installedState_ = std::move(job->installed);
        updates_ = std::move(job->updates);
    }
    for (auto& r : mods_) {
        if (const auto* upd = updateForMod(r.mod.name)) r.updateVersion = wide(upd->latestVersion);
        else r.updateVersion.clear();
    }
    if (view_ == View::Updates) {
        const int prevSel = setSel_;
        buildUpdates();
        if (prevSel < static_cast<int>(rows_.size()) && selectable(rows_[prevSel])) setSel_ = prevSel;
        else {
            setSel_ = 0;
            while (setSel_ < static_cast<int>(rows_.size()) && !selectable(rows_[setSel_])) setSel_++;
        }
    }
    if (!updates_.empty() && (!updateNotified_ || forceToast)) {
        updateNotified_ = true;
        bool restart = false;
        for (const auto& u : updates_) restart |= u.restartRequired;
        std::wstring msg;
        if (updates_.size() == 1) {
            msg = wide(updates_[0].name) + L" " + wide(updates_[0].latestVersion) + tr(L" available  ·  F3 → Updates");
        } else {
            msg = std::to_wstring(updates_.size()) + tr(L" updates available  ·  F3 → Updates");
        }
        feed().post(L"LUZ UPDATE", msg.c_str(), restart ? Tone::Warning : Tone::Info, Icon::Update, true);
        (void)t;
        wake();
    } else if (forceToast && view_ == View::Updates) {
        status_ = updateCheckFailed_ ? tr(L"Could not reach update catalog (offline)")
                                     : tr(L"All installed components are up to date");
        statusTone_ = updateCheckFailed_ ? Tone::Warning : Tone::Success;
    }
}

void Screen::launchInstaller(bool autoUpdate, double t) {
    const std::wstring exe = luz::findInstalledLuzInstaller();
    if (exe.empty()) {
        ShellExecuteW(nullptr, L"open", luz::kLuzReleasesUrl, nullptr, nullptr, SW_SHOWNORMAL);
        status_ = tr(L"Luz Installer not installed — opened Releases page");
        statusTone_ = Tone::Warning;
        toast(tr(L"INSTALLER"), status_, t, Tone::Warning);
        return;
    }
    saveResume();
    std::wstring cmd = L"\"" + exe + L"\" --from-game";
    if (autoUpdate) cmd += L" --auto-update";
    cmd += L" --pid " + std::to_wstring(GetCurrentProcessId());
    cmd += L" --mods \"" + modsDir_ + L"\"";

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::wstring mutableCmd = cmd;
    if (CreateProcessW(exe.c_str(), mutableCmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        AllowSetForegroundWindow(pi.dwProcessId);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        status_ = tr(L"Luz Installer opened…");
        statusTone_ = Tone::Success;
        feed().post(L"LUZ", status_.c_str(), Tone::Info, Icon::Update, false);
    } else {
        status_ = tr(L"Could not start Luz Installer");
        statusTone_ = Tone::Error;
        toast(tr(L"INSTALLER"), status_, t, Tone::Error);
    }
}

void Screen::buildUpdates() {
    rows_.clear();
    rowsManifest_ = nullptr;
    if (!updates_.empty()) {
        SetRow updNow;
        updNow.action = true;
        updNow.index = 1;
        updNow.title = tr(L"Update now (Installer)");
        bool restart = false;
        std::wstring summary;
        for (const auto& u : updates_) {
            restart |= u.restartRequired;
            if (!summary.empty()) summary += L", ";
            summary += wide(u.name) + L" " + wide(u.latestVersion);
        }
        updNow.sub = summary + L"  ·  " + tr(restart ? L"Game restart required" : L"Hot-reload in game");
        rows_.push_back(std::move(updNow));
    }

    SetRow openInst;
    openInst.action = true;
    openInst.index = 2;
    openInst.title = tr(L"Open Luz Installer");
    openInst.sub = tr(L"Manage components, LuzLink & VODKA paths");
    rows_.push_back(std::move(openInst));

    SetRow checkRow;
    checkRow.action = true;
    checkRow.index = 3;
    checkRow.title = tr(L"Check for updates");
    if (updateChecking_) checkRow.sub = tr(L"Checking for updates…");
    else if (updateCheckFailed_) checkRow.sub = tr(L"Could not reach update catalog (offline)");
    else if (updateChecked_ && updates_.empty()) checkRow.sub = tr(L"All installed components are up to date");
    else checkRow.sub = tr(L"Press 5 to check now");
    rows_.push_back(std::move(checkRow));

    if (!updates_.empty()) {
        SetRow h;
        h.header = true;
        h.title = tr(L"AVAILABLE UPDATES");
        rows_.push_back(std::move(h));
        for (int i = 0; i < static_cast<int>(updates_.size()); ++i) {
            const auto& u = updates_[i];
            SetRow r;
            r.action = true;
            r.index = 100 + i;
            r.title = wide(u.name) + L"  ·  " + wide(u.installedVersion) + L"  →  " + wide(u.latestVersion);
            r.sub = tr(u.restartRequired ? L"Game restart required" : L"Hot-reload in game");
            if (u.pulledByDependency) r.sub += L"  ·  " + tr(L"Required dependency update");
            rows_.push_back(std::move(r));
        }
    }

    if (installedState_.components.empty()) {
        installedState_ = luz::loadInstalledState(modsDir_, utf8(kLuzVersion), utf8(hostVersion_));
    }
    if (!installedState_.components.empty()) {
        SetRow h;
        h.header = true;
        h.title = tr(L"INSTALLED");
        rows_.push_back(std::move(h));
        for (const auto& c : installedState_.components) {
            SetRow r;
            std::wstring label = wide(c.id);
            if (c.id == "luzhook") label = L"LuzHook";
            else if (c.id == "luz") label = L"Luz";
            else if (c.id == "luzmenu") label = L"LuzMenu";
            else if (c.id == "luzlink") label = L"LuzLink";
            r.title = label + L"  ·  " + wide(c.version);
            rows_.push_back(std::move(r));
        }
    }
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
    list_.reset();
    status_.clear();
    deleteArmed_ = -1;
    setSel_ = 0;
    if (v == View::Profiles) buildProfiles();
    else if (v == View::Safe) buildSafe();
    else if (v == View::History) buildHistory();
    else if (v == View::Updates) buildUpdates();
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

void Screen::toast(const std::wstring& title, const std::wstring& sub, double t, Tone tone) {
    (void)t;
    feed().post(title.c_str(),sub.c_str(),tone,title.starts_with(tr(L"PROFILE"))?Icon::Profile:Icon::Settings,!want_);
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

// Has LuzHook reload every plugin (Luz too: it comes back where it was, from resume.txt).
void Screen::reloadNow(double t) {
    using ReloadFn = void (*)();
    HMODULE hook = GetModuleHandleW(host_.c_str());
    auto fn = hook ? reinterpret_cast<ReloadFn>(GetProcAddress(hook, "pluginsReload")) : nullptr;
    if (!fn) {
        status_ = tr(L"Could not reload the plugins: press Insert");
        statusTone_ = Tone::Error;
        return;
    }
    saveResume();
    fn();
    reloadSentAt_ = t;
}

void Screen::write(SetRow& r, const std::string& before, double t) {
    const Manifest& m = *rowsManifest_;
    const auto label = trm(m, r.item->label);
    auto describe = [&](const std::string& value) {
        const auto& it = *r.item;
        if (it.type == SettingType::Toggle) return tr(value == it.on ? L"On" : L"Off");
        for (const auto& opt : it.options)
            if (opt.value == value) return trm(m, opt.label);
        return wide(value) + (it.setting == "ui.blur" || it.setting == "ui.neon" || it.setting == "ui.transparency"
                                ? L" %" : L"");
    };
    const auto change = describe(before) + L"  \u2192  " + describe(r.value);
    auto remember = [&] {
        const auto& text = statusTone_ == Tone::Success ? change : status_;
        feed().post(label.c_str(), text.c_str(), statusTone_, Icon::Settings, false);
    };
    if (rowsFile_.empty() || !settingSet(m, rowsFile_, r.item->setting, r.value)) {
        status_ = tr(L"Could not write ") +
                  (rowsFile_.empty() ? wide(m.settingsFile) : rowsFile_.substr(rowsFile_.find_last_of(L'\\') + 1));
        statusTone_ = Tone::Error;
        remember();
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
        statusTone_ = Tone::Success;
        remember();
        return;
    }
    if (safeStart_) recordChange(luzDir_ + L"\\session.txt", {rowsMod_, r.item->setting, before, r.value});
    if (r.item->type == SettingType::Key) findConflicts();
    const std::string& a = m.applies;
    if (a == "live") {
        status_ = tr(L"Applied");
        statusTone_ = Tone::Success;
    } else if (a == "reload") {
        status_ = live_ ? tr(L"Applying…") : tr(L"Saved: press Insert to apply");
        statusTone_ = Tone::Warning;
        scheduleReload(t);
    } else {
        status_ = tr(L"Saved: applies at the next game start");
        statusTone_ = Tone::Warning;
    }
    remember();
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
    if (r.mod.locked) {  // LuzHook: it loads every plugin, Luz included
        r.error = tr(L"LuzHook always stays on: it loads the plugins");
        return;
    }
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
    bool failed = false;
    for (ModRow& r : mods_) {
        if (r.mod.locked) continue;
        const bool want = std::find(p.on.begin(), p.on.end(), r.mod.name) != p.on.end();
        if (r.mod.enabled == want) continue;
        switchMod(r, want, t);
        if (r.mod.enabled == want) (want ? on : off)++;
        else failed = true;
    }
    findConflicts();
    std::wstring sub = on || off ? std::to_wstring(on) + tr(L" on, ") + std::to_wstring(off) + tr(L" off")
                                 : tr(L"Already like this");
    if (failed) sub = tr(L"Could not apply all changes");
    const auto tone = failed ? Tone::Error : on || off ? Tone::Success : Tone::Info;
    if (want_) {
        feed().post(p.name.c_str(),sub.c_str(),tone,Icon::Profile,false);
        status_ = sub;
        statusTone_ = tone;
    } else {
        toast(tr(L"PROFILE") + L"  ·  " + upper(p.name), sub, t, tone);
    }
}

void Screen::undoCrashed(double t) {
    for (const Change& c : safe_) {
        for (ModRow& r : mods_) {
            if (r.mod.name != c.mod) continue;
            if (c.setting.empty()) {
                std::wstring err;
                if (setEnabled(r.mod, c.before == "1", &err) && r.mod.kind == ModKind::HookPlugin) scheduleReload(t);
            } else if (r.hasManifest) {
                const std::wstring file = settingsPath(r.manifest, dir_);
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
    list_.reset();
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
        buildSettings(r.manifest, settingsPath(r.manifest, dir_), r.mod.name);
        view_ = v;
        if (resumeRow_ >= 0 && resumeRow_ < static_cast<int>(rows_.size()) && selectable(rows_[resumeRow_]))
            setSel_ = resumeRow_;
    } else if (v == View::Profiles || v == View::Luz || v == View::History || v == View::Updates) {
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
            const auto hint = tr(L"No profiles yet: open Luz, Profiles");
            if (want_) {
                status_ = hint;
                statusTone_ = Tone::Info;
            } else {
                toast(tr(L"PROFILE"), hint, t, Tone::Info);
            }
            return;
        }
        int active = -1;
        for (int i = 0; i < static_cast<int>(profiles_.size()) && active < 0; i++) {
            std::set<std::wstring> want(profiles_[i].on.begin(), profiles_[i].on.end()), have;
            for (const ModRow& r : mods_)
                if (r.mod.enabled && !r.mod.locked) have.insert(r.mod.name);
            if (want == have) active = i;
        }
        applyProfile((active + 1) % static_cast<int>(profiles_.size()), t);
        if (view_ == View::Profiles) buildProfiles();
        return;
    }
    if (!isOpen_) return;
    // The tabs: Mods, Profiles, Luz, History, Updates.
    if ((k == Key::TabPrev || k == Key::TabNext) && view_ != View::Safe && !capturing_) {
        static const View tabs[] = {View::Mods, View::Profiles, View::Luz, View::History, View::Updates};
        int cur = view_ == View::Profiles ? 1 : view_ == View::Luz ? 2 : view_ == View::History ? 3 : view_ == View::Updates ? 4 : 0;
        int next = (cur + (k == Key::TabNext ? 1 : 4)) % 5;
        if (view_ == View::ModSettings) next = k == Key::TabNext ? 1 : 4;
        showView(tabs[next], t, k == Key::TabNext ? 1 : -1);
        return;
    }
    if (view_ == View::Mods) {
        ModRow* r = currentMod();
        switch (k) {
        case Key::Up: moveSel(-1); break;
        case Key::Down: moveSel(1); break;
        case Key::Left: if (r) favorite(*r); break;
        case Key::Right:
            if (r && r->hasManifest && !r->manifest.pages.empty()) {
                showView(View::ModSettings, t, 1);
                buildSettings(r->manifest, settingsPath(r->manifest, dir_), r->mod.name);
                setSel_ = 0;
                while (setSel_ < static_cast<int>(rows_.size()) && !selectable(rows_[setSel_])) setSel_++;
            }
            break;
        case Key::Back: want_ = false; break;
        case Key::Switch:
            if (r) {
                switchMod(*r, !r->mod.enabled, t);
                const auto message = r->error.empty() ? tr(r->mod.enabled ? L"On" : L"Off") : r->error;
                feed().post(r->name.c_str(), message.c_str(), r->error.empty() ? Tone::Info : Tone::Error,
                            Icon::Mods, false);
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
                if (m.mod.enabled && !m.mod.locked) p.on.push_back(m.mod.name);
            profiles_.push_back(p);
            const bool ok = saveProfiles(luzDir_ + L"\\profiles.txt", profiles_);
            buildProfiles();
            setSel_ = static_cast<int>(profiles_.size()) - 1;
            status_ = ok ? tr(L"Profile saved") : tr(L"Could not save profiles.txt");
            statusTone_ = ok ? Tone::Success : Tone::Error;
            feed().post(name.c_str(), status_.c_str(), statusTone_, Icon::Profile, false);
        } else if (k == Key::Delete && r.index >= 0) {
            if (deleteArmed_ != r.index) {
                deleteArmed_ = r.index;
                status_ = tr(L"Press again to delete it");
                statusTone_ = Tone::Warning;
                return;
            }
            const auto removed = profiles_[r.index].name;
            profiles_.erase(profiles_.begin() + r.index);
            const bool ok = saveProfiles(luzDir_ + L"\\profiles.txt", profiles_);
            buildProfiles();
            setSel_ = std::min(setSel_, static_cast<int>(rows_.size()) - 1);
            deleteArmed_ = -1;
            status_ = ok ? tr(L"Profile deleted") : tr(L"Could not save profiles.txt");
            statusTone_ = ok ? Tone::Success : Tone::Error;
            feed().post(removed.c_str(), status_.c_str(), statusTone_, Icon::Profile, false);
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
    if (view_ == View::Updates) {
        if (k != Key::Switch) return;
        if (r.index == 1 || r.index >= 100) launchInstaller(true, t);
        else if (r.index == 2) launchInstaller(false, t);
        else if (r.index == 3) {
            startUpdateCheck(true);
            buildUpdates();
        }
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
    if (startup_) {
        startup_=false;
        notices_.start(true);
        if (updateCheckEnabled_) startUpdateCheck(false);
        banner_=!InterlockedExchange(&feed().greeted,1) && kit_.look.banner && !want_ && resumeView_<0 && !resumeToast_;
        if (banner_) {
            rescan();
            int enabled=static_cast<int>(locked_.size());
            bool menu=false;
            for (const auto& mod : mods_) {
                if (mod.mod.enabled) ++enabled;
                if (mod.mod.enabled && !_wcsicmp(mod.mod.name.c_str(),L"LuzMenu.asi")) menu=true;
            }
            bannerWarning_=!conflicts_.empty();
            bannerInfo_=std::to_wstring(enabled)+L" Mods"+tr(L" active");
            const auto menuKey=vkFromName(iniGet(luzDir_+L"\\LuzMenu.ini","keys.open","F2"));
            if (menu) bannerKeys_=wide(vkLabel(menuKey))+L"   LUZMENU        ·        ";
            bannerKeys_+=wide(vkLabel(openVk_))+L"   MANAGER";
        }
    }
    if (want_ || feed().card==2 || (bannerAt_>=0 && t-bannerAt_>=5)) banner_=false;
    if (want_ && !isOpen_) {
        openNow(t);
        cardLock_.claim();  // LuzMenu closes
    } else if (!want_ && isOpen_) {
        isOpen_ = false;
        capturing_ = false;
    } else if (isOpen_ && cardLock_.lost()) {
        want_ = false;  // LuzMenu opened: one card at a time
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
    if (reloadAt_ >= 0 && t >= reloadAt_ && !capturing_) {
        reloadAt_ = -1;
        reloadNow(t);
    }
    // Still here a while after asking: LuzHook did not reload (the game's script thread is not ticking).
    if (reloadSentAt_ >= 0 && t - reloadSentAt_ > 3) {
        reloadSentAt_ = -1;
        DeleteFileW((luzDir_ + L"\\resume.txt").c_str());
        status_ = tr(L"Could not reload the plugins: press Insert");
        statusTone_ = Tone::Error;
        toast(L"LUZ", status_, t, Tone::Error);
    }
    notices_.tick(t,want_,kit_.look);
    pollUpdateCheck(t);
}

// ---- Paint ------------------------------------------------------------------------------------------------------

void Screen::paint(Gfx& g, float w, float h, double t) {
    const double dt = std::min(0.1, std::max(0.0, t - last_));
    last_ = t;
    amount_ = kit_.look.animate ? clamp01(amount_ + (want_ ? dt / 0.28 : -dt / 0.2)) : (want_ ? 1.f : 0.f);
    kit_.prepare(g, h);
    if (amount_ > 0) paintCard(g, w, h, t, kit_.look.motion() ? dt : 5.0);
    if (banner_) {
        if (bannerAt_<0) bannerAt_=t;
        kit_.welcome(g,w,t-bannerAt_,tr(bannerWarning_?L"Check your keys":L"Welcome back"),bannerInfo_,bannerKeys_,bannerWarning_);
    }
    notices_.paint(kit_,g,w,t,amount_,banner_ ? 220*kit_.scale() : 0);
}

void Screen::paintCard(Gfx& g, float w, float h, double t, double dt) {
    const Card c = kit_.beginCard(g, w, h, amount_, t - openedAt_, L"MANAGER");
    const float s = c.s, x0 = c.x0, x1 = c.x1;
    const double since = c.since;

    // How many mods are lit.
    int lit = static_cast<int>(locked_.size()), total = static_cast<int>(mods_.size() + locked_.size());
    for (const auto& m : mods_) lit += m.mod.enabled;
    const auto summary = std::to_wstring(lit) + tr(L" OF ") + std::to_wstring(total) + tr(L" ON");
    kit_.textMid(g, summary, heading(26, s), x1, c.y + 54 * s, white(), 2);
    const int segments = std::clamp(total, 1, 16);
    const float step = 166 * s / segments;
    for (int i = 0; i < segments; ++i) {
        float x = x1 - (segments - i) * step;
        bool on = i * total < lit * segments;
        g.dc->FillRoundedRectangle(D2D1::RoundedRect({x + 3 * s, c.y + 81 * s, x + step, c.y + 89 * s},
                                                     3 * s, 3 * s), kit_.solid(on ? green() : white(0.23f)));
    }

    // The page: it slides in from the side it was entered from.
    kit_.beginPage(g, c, t - pageAt_, pageDir_);

    const bool mods = view_ == View::Mods;
    ModRow* cur = currentMod();
    const float titleCy = c.y + kTitleY * s;
    if (view_ == View::ModSettings && cur) {
        std::wstring file;
        if (!cur->manifest.settingsFile.empty()) {
            file = wide(cur->manifest.settingsFile);
            file = file.substr(file.find_last_of(L"\\/") == std::wstring::npos ? 0 : file.find_last_of(L"\\/") + 1);
        }
        kit_.backTitle(g, c, upper(cur->name), file);
    } else if (view_ == View::Safe) {
        kit_.icon(g,Icon::System,x0+16*s,titleCy,34*s,amber());
        kit_.textMid(g,tr(L"SAFE START"),heading(32,s),x0+46*s,titleCy,amber());
        kit_.textMid(g,std::to_wstring(safe_.size())+(lang_=="de"?L" ÄNDERUNGEN":L" CHANGES"),
                     heading(22,s),x1,titleCy,muted(),2);
    } else {
        const int active = view_ == View::Profiles ? 1 : view_ == View::Luz ? 2 : view_ == View::History ? 3 : view_ == View::Updates ? 4 : 0;
        const std::wstring updTab = updates_.empty() ? tr(L"UPDATES")
                                                     : tr(L"UPDATES") + L" (" + std::to_wstring(updates_.size()) + L")";
        kit_.tabs(g,c,{{tr(L"MODS"),Icon::Mods},{tr(L"PROFILES"),Icon::Profile},
                       {tr(L"LUZ"),Icon::Settings},{tr(L"HISTORY"),Icon::History},{updTab,Icon::Update}},active,t);
    }

    // The list.
    const float top = kit_.listTop(c), bottom = kit_.listBottom(c);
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
    if (selIdx >= 0) {
        const float above = !mods && selIdx > 0 && rows_[selIdx - 1].header ? geo[selIdx - 1].h : 0;
        kit_.scrollTo(list_, geo[selIdx].y, geo[selIdx].h, above, total_h, view, dt);
    } else {
        kit_.scrollTo(list_, -1, 0, 0, total_h, view, dt);
    }
    const float scroll = list_.scroll;
    kit_.beginList(g, c, list_, selIdx >= 0 ? top + geo[selIdx].y - scroll : 0, selIdx >= 0 ? geo[selIdx].h : 0, dt);
    auto onLightAt = [&](float y, float rh) { return kit_.onLight(list_, selIdx >= 0, y, rh); };

    const Font nameF = font(kUiDisplay, 28 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0, 420 * s);
    const Font subF = font(kUi, 20 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 470 * s);

    if (mods) {
        if (mods_.empty())
            kit_.textMid(g, tr(L"No mods in mods\\Luz yet"), font(kUi, 26 * s), x0, top + 40 * s, white(0.55f));
        for (size_t i = 0; i < mods_.size(); i++) {
            ModRow& r = mods_[i];
            r.knob = approach(r.knob, r.mod.enabled ? 1.f : 0.f, dt, 18);
            const float y = top + geo[i].y - scroll, rh = geo[i].h, cy = y + rh / 2;
            if (y > bottom || y + rh < top) continue;
            const bool hl = onLightAt(y, rh);
            const auto fg=hl ? ink() : white();
            const auto dim=hl ? ink(0.7f) : muted();
            const float light=kit_.look.motion() ? ignite(since-(0.15+0.04*std::min<size_t>(i,5))) : 1;
            if (!kit_.logo(g,r.logo,x0,cy,r.mod.enabled)) {
                if (r.mod.locked || !_wcsicmp(r.mod.name.c_str(),L"LuzMenu.asi")) {
                    kit_.letterChip(g,x0,cy,r.mod.locked?1:0,r.knob,hl,L"",light);
                    kit_.icon(g,r.mod.locked?Icon::System:Icon::Hud,x0+23*s,cy,30*s,r.mod.enabled?ink():white());
                } else kit_.letterChip(g,x0,cy,r.color,r.knob,hl,r.monogram,light);
            }
            const float tx=x0+66*s;
            Font ver=font(kUi,18*s,DWRITE_FONT_WEIGHT_SEMI_BOLD);
            ver.maxWidth=105*s;
            const auto version=wide(r.manifest.info.version);
            Font label=nameF;
            label.maxWidth=std::min(label.maxWidth,x1-tx-170*s-kit_.size(g,version,ver).width);
            kit_.textMid(g,r.name,label,tx,cy-13*s,fg);
            float after=tx+kit_.size(g,r.name,label).width+14*s;
            if (!version.empty()) {
                kit_.textMid(g,version,ver,after,cy-12*s,dim);
                after+=kit_.size(g,version,ver).width+12*s;
            }
            if (!r.updateVersion.empty()) {
                const std::wstring badge = L"↑ " + r.updateVersion;
                kit_.textMid(g, badge, ver, after, cy - 12 * s, hl ? rgba(139, 66, 0) : rgba(kAqua));
                after += kit_.size(g, badge, ver).width + 10 * s;
            }
            if (r.favorite) kit_.icon(g,Icon::Star,after+11*s,cy-13*s,22*s,hl?rgba(171,86,0):amber(),true);
            const auto* clash = r.mod.enabled ? conflictOf(r.mod.name, "") : nullptr;
            if (clash) {
                std::wstring k = wide(vkLabel(clash->first.vk));
                kit_.icon(g,Icon::Conflict,tx+10*s,cy+17*s,20*s,hl?rgba(139,66,0):amber());
                kit_.textMid(g, tr(L"Key conflict: ") + k + L"  ·  " + clash->second.owner, subF, tx+28*s, cy + 16 * s,
                             hl ? rgba(139, 66, 0) : amber());
            } else {
                kit_.textMid(g, r.sub, subF, tx, cy + 16 * s, hl ? ink(0.74f) : muted());
            }
            if (r.mod.locked) kit_.textMid(g,L"SYSTEM",heading(21,s),x1,cy,hl?ink(0.72f):green(),2);
            else kit_.toggle(g,x1,cy,r.knob,hl);
            if (!r.manifest.pages.empty()) kit_.chevron(g, x1 - 64 * s - 26 * s, cy, hl ? ink(0.45f) : white(0.4f));
            if (i + 1 < mods_.size() && !hl && !onLightAt(y + rh, rh)) kit_.separator(g, x0, x1, y + rh);
        }
    } else {
        const Font labelF = font(kUi, 27 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 342 * s);
        const Font valueF = font(kUi, 25 * s);
        const Font dimF = font(kUi, 22 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0);
        // The profile that matches the mods that are on now.
        std::set<std::wstring> have;
        for (const ModRow& m : mods_)
            if (m.mod.enabled && !m.mod.locked) have.insert(m.mod.name);
        for (size_t i = 0; i < rows_.size(); i++) {
            SetRow& r = rows_[i];
            const float y = top + geo[i].y - scroll, rh = geo[i].h, cy = y + rh / 2;
            if (y > bottom || y + rh < top) continue;
            if (r.header) {
                kit_.section(g, c, r.title, y + rh - 25 * s, view_ == View::Safe);
                continue;
            }
            const bool hl = onLightAt(y, rh);
            const D2D1_COLOR_F fg = hl ? ink() : white(), dim = hl ? ink(0.7f) : muted();
            if (r.action) {
                if (view_==View::History) {
                    const auto& item=history_[i];
                    const auto col=toneColor(item.data.tone);
                    kit_.icon(g,item.data.icon,x0+22*s,cy,36*s,hl?ink():col);
                    Font line=font(kUi,24*s,DWRITE_FONT_WEIGHT_SEMI_BOLD);
                    line.maxWidth=x1-x0-110*s;
                    kit_.textMid(g,r.title,line,x0+60*s,cy-13*s,fg);
                    line.size = subF.size;
                    kit_.textMid(g,r.sub,line,x0+60*s,cy+17*s,dim);
                    noticeMark(g.dc,kit_.solid(col),x1-15*s,cy,14*s,item.data.tone);
                    continue;
                }
                bool isActive=false;
                int color=0;
                Icon id=Icon::Plus;
                if (view_==View::Profiles && r.index>=0) {
                    const Profile& p=profiles_[r.index];
                    isActive=std::set<std::wstring>(p.on.begin(),p.on.end())==have;
                    static constexpr Icon symbols[]={Icon::World,Icon::Conflict,Icon::Car,Icon::Camera,Icon::Place,
                                                     Icon::Star,Icon::Weather,Icon::Clock,Icon::Player,Icon::Profile};
                    unsigned hash = 2166136261u;
                    for (auto ch : p.name) hash = (hash ^ towlower(ch)) * 16777619u;
                    unsigned slot = p.name == L"Story" ? 0 : p.name == L"Chaos" ? 1 :
                                    p.name == L"Cruise" ? 2 : p.name == L"Showcase" ? 3 : 4 + hash % 6;
                    id = symbols[slot];
                    color = slot < 4 ? (1 + slot * 3) % 5 : (hash / 6) % 5;
                } else if (view_==View::Safe) {
                    color=r.index==0?2:1;
                    id=r.index==0 ? Icon::Undo : Icon::Check;
                } else if (view_==View::Updates) {
                    if (r.index == 1) { color = 0; id = Icon::Update; }
                    else if (r.index == 2) { color = 1; id = Icon::Mods; }
                    else if (r.index == 3) { color = 3; id = Icon::Check; }
                    else { color = 2; id = Icon::Update; }
                }
                const float cs=kit_.letterChip(g,x0,cy,color,1,hl,L"",kit_.look.motion()?ignite(since-0.1):1);
                kit_.icon(g,id,x0+cs/2,cy,30*s,ink());
                const float tx = x0 + cs + 20 * s;
                Font wideName = nameF;
                wideName.maxWidth = x1 - tx - (isActive ? 110 : 0) * s;
                kit_.textMid(g, r.title, wideName, tx, cy - 13 * s, fg);
                kit_.textMid(g, r.sub, subF, tx, cy + 16 * s, hl ? ink(0.74f) : muted());
                if (isActive) kit_.chip(g, tr(L"ACTIVE"), x1, cy, hl ? kChipLight : kChipCard, t);
                continue;
            }
            if (!r.item) {  // a line of text (safe start: what was changed; updates: installed list)
                if (view_==View::Safe) {
                    g.dc->DrawLine({x0+18*s,y},{x0+18*s,y+rh},kit_.solid(amber(0.36f)),2*s);
                    g.dc->FillEllipse(D2D1::Ellipse({x0+18*s,cy},5*s,5*s),kit_.solid(amber()));
                } else if (view_ == View::Updates) {
                    g.dc->FillEllipse(D2D1::Ellipse({x0 + 14 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(green()));
                }
                auto info=dimF;
                info.maxWidth-=48*s;
                kit_.textMid(g,r.title,info,x0+(view_==View::Updates?32*s:42*s),cy,white(0.86f));
                continue;
            }
            const Setting& it = *r.item;
            const Manifest& m = *rowsManifest_;
            if (it.type == SettingType::Info) {
                kit_.textMid(g, trm(m, it.label), dimF, x0, cy, muted());
                continue;
            }
            kit_.textMid(g, trm(m, it.label), labelF, x0 + 4 * s, cy, fg);
            switch (it.type) {
            case SettingType::Toggle: {
                r.knob = approach(r.knob, r.value == it.on ? 1.f : 0.f, dt, 18);
                kit_.toggle(g, x1, cy, r.knob, hl);
                kit_.textMid(g, tr(r.value == it.on ? L"On" : L"Off"), valueF, x1 - 64 * s - 18 * s, cy, dim, 2);
                break;
            }
            case SettingType::Choice: {
                const int n = static_cast<int>(it.options.size());
                const int ci = choiceIndex(it, r.value);
                const std::wstring count = std::to_wstring(ci + 1) + L" / " + std::to_wstring(n);
                kit_.choice(g, x1, cy, fg, dim, count, ci >= 0 ? trm(m, it.options[ci].label) : wide(r.value), ci >= 0);
                break;
            }
            case SettingType::Slider: {
                const double v = atof(r.value.c_str());
                r.shown = approach(r.shown, clamp01((v - it.min) / (it.max - it.min)), dt, 20);
                long idx = std::lround((v - it.min) / it.step);
                std::wstring label;
                if (idx >= 0 && idx < static_cast<long>(it.labels.size())) {
                    label = trm(m, it.labels[idx]);
                } else {
                    char b2[64];
                    snprintf(b2, sizeof(b2), it.format.empty() ? "%g" : it.format.c_str(), v);
                    label = wide(b2);
                }
                kit_.slider(g, x1, cy, r.shown, hl, label, fg);
                break;
            }
            case SettingType::Key: {
                const bool hot = capturing_ && static_cast<int>(i) == setSel_;
                const int vk = keyVk(m, r.value);
                std::wstring label = hot ? tr(L"PRESS A KEY") : vk ? wide(vkLabel(vk)) : tr(L"NONE");
                const bool clash = !hot && conflictOf(rowsMod_, it.setting) != nullptr;
                kit_.chip(g, label, x1, cy,
                          hot ? kChipWaiting : clash ? (hl ? kChipClashLight : kChipClash) : hl ? kChipLight : kChipCard,
                          t);
                break;
            }
            default: break;
            }
            if (i + 1 < rows_.size() && !rows_[i + 1].header && !hl && !onLightAt(y + rh, rh))
                kit_.separator(g, x0, x1, y + rh);
        }
    }
    kit_.endList(g, c, list_, total_h);

    // What the chosen row is.
    std::wstring title, meta, body, status = status_;
    Tone tone = statusTone_;
    auto clashText = [&](const std::pair<KeyUse, KeyUse>& p) {
        return wide(vkLabel(p.first.vk)) + tr(L" is also: ") + p.second.owner + L"  ·  " + p.second.what;
    };
    if (mods && cur) {
        title = upper(cur->name);
        meta = cur->meta;
        body = !cur->desc.empty() ? cur->desc
                                  : tr(L"No description yet: a .luz.json manifest in mods\\Luz can describe it and its settings.");
        if (!cur->error.empty()) {
            status = cur->error;
            tone = Tone::Error;
        } else if (cur->mod.enabled != cur->startedOn) {
            const bool on = cur->mod.enabled;
            tone = Tone::Warning;
            if (cur->mod.kind == ModKind::HookPlugin)
                status = live_ ? tr(on ? L"Switching on now…" : L"Switching off now…")
                               : tr(on ? L"Switched on: press Insert to load it" : L"Switched off: press Insert to unload it");
            else
                status = tr(on ? L"Loads at the next game start" : L"Unloads at the next game start");
        } else if (const auto* cl = cur->mod.enabled ? conflictOf(cur->mod.name, "") : nullptr) {
            status = clashText(*cl);
            tone = Tone::Warning;
        } else if (!cur->updateVersion.empty()) {
            status = tr(L"Update available: ") + cur->updateVersion + tr(L"  ·  Open Updates tab (9)");
            tone = Tone::Info;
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
            tone = Tone::Info;
        } else if (status.empty() && it.type == SettingType::Key) {
            if (const auto* cl = conflictOf(rowsMod_, it.setting)) {
                status = clashText(*cl);
                tone = Tone::Warning;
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
    } else if (view_==View::History && selIdx>=0) {
        const auto& item=history_[selIdx];
        title=item.data.source;
        meta=tr(L"Session history")+L"  ·  "+std::to_wstring(selIdx+1)+L" / "+std::to_wstring(history_.size());
        body=item.data.message;
    } else if (view_ == View::Safe) {
        title = tr(L"SAFE START");
        meta = L"Luz\\session.txt";
        body = tr(L"Changed in Luz during the last game, which then crashed. If one of them caused it, undo them.");
    } else if (view_ == View::Updates && selIdx >= 0) {
        const SetRow& r = rows_[selIdx];
        title = upper(r.title);
        meta = L"Luz Installer  ·  VODKA";
        if (r.index >= 100 && r.index - 100 < static_cast<int>(updates_.size())) {
            const auto& u = updates_[r.index - 100];
            const std::string& cl = lang_ == "de" && !u.changelogDe.empty() ? u.changelogDe : u.changelogEn;
            body = !cl.empty() ? wide(cl) : r.sub;
        } else {
            body = r.sub;
        }
    }
    kit_.detail(g, c, title, meta, body, status, tone);

    kit_.endPage(g);

    // The keys, at the bottom right.
    std::vector<Hint> hints;
    const std::wstring openKey = wide(vkLabel(openVk_));
    if (capturing_) {
        hints.push_back({tr(L"KEEP"), L"ESC"});
    } else if (mods) {
        if (cur && !cur->manifest.pages.empty()) hints.push_back({tr(L"SETTINGS"), L"6"});
        if (cur && !cur->mod.locked) hints.push_back({tr(L"SWITCH"),L"5"});
        if (cur) hints.push_back({tr(cur->favorite?L"UNSTAR":L"FAVORITE"),L"4"});
        hints.push_back({tr(L"CLOSE"), openKey});
    } else if (view_ == View::Profiles) {
        const bool onProfile = selIdx >= 0 && rows_[selIdx].index >= 0;
        hints.push_back({onProfile ? tr(L"APPLY") : tr(L"SAVE"), L"5"});
        if (onProfile) hints.push_back({tr(L"DELETE"), L"DEL"});
        hints.push_back({tr(L"CLOSE"), openKey});
    } else if (view_==View::History) {
        hints.push_back({tr(L"CLOSE"),openKey});
    } else if (view_ == View::Updates) {
        hints.push_back({tr(L"RUN"), L"5"});
        hints.push_back({tr(L"CLOSE"), openKey});
    } else if (view_ == View::Safe) {
        hints.push_back({tr(L"CHOOSE"), L"5"});
    } else {
        hints.push_back({tr(L"CHANGE"), L"4  6"});
        hints.push_back({view_ == View::Luz ? tr(L"CLOSE") : tr(L"BACK"), view_ == View::Luz ? openKey : L"0"});
    }
    // The hook and Luz, always on.
    std::wstring always = hostName_ + (hostVersion_.empty() ? L"" : L" " + hostVersion_);
    always += L"  ·  Luz " + std::wstring(kLuzVersion);
    kit_.footer(g, c, hints, always, t);

    kit_.endCard(g);
}

}  // namespace luz::ui
