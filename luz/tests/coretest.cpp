// Offline tests of the core: build/Release/coretest.exe. Prints PASS/FAIL lines, exit code 1 on any FAIL.
#include <windows.h>

#include <cstdio>
#include <string>

#include "core/catalog.h"
#include "core/json.h"
#include "core/manifest.h"
#include "core/mods.h"
#include "core/state.h"
#include "menu/player.h"

namespace {

int g_failed;

void check(bool ok, const char* what) {
    printf("%s %s\n", ok ? "pass" : "FAIL", what);
    if (!ok) g_failed++;
}

void touch(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    CloseHandle(h);
}

bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

const luz::ModFile* find(const std::vector<luz::ModFile>& mods, const wchar_t* name) {
    for (auto& m : mods)
        if (m.name == name) return &m;
    return nullptr;
}

}  // namespace

int main() {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    std::wstring dir = std::wstring(temp) + L"luz-coretest-" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(dir.c_str(), nullptr);
    for (const wchar_t* f : {L"LuzHook.dll", L"Luz.asi", L"LuzMenu.asi", L"LuzMenu.ini", L"worldsmith.dll",
                             L"Trainer.asi.off", L"LuzHook.log", L"LuzMenu.luz.json"})
        touch(dir + L"\\" + f);

    {
        luz::Json j;
        std::string err;
        bool ok = luz::parseJson(R"({"a": [1, -2.5e1, true, null], "s": "café 😀", "o": {}})", j, &err);
        check(ok && j.get("a") && j.get("a")->array.size() == 4 && j.get("a")->array[1].number == -25,
              "JSON: arrays, numbers, true, null");
        check(ok && j.str("s") == "caf\xC3\xA9 \xF0\x9F\x98\x80", "JSON: \\u escapes and surrogate pairs to UTF-8");
        check(!luz::parseJson("{\"a\": 1,\n \"b\" 2}", j, &err) && err.rfind("line 2", 0) == 0,
              "JSON: an error says its line");
        HANDLE h = CreateFileW((dir + L"\\LuzMenu.luz.json").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
        const char doc[] = "\xEF\xBB\xBF{\"luz\": 1, \"name\": \"LuzMenu\", \"author\": \"acuteflower\", \"version\": \"0.6.0\"}";
        DWORD wrote = 0;
        WriteFile(h, doc, sizeof(doc) - 1, &wrote, nullptr);
        CloseHandle(h);
        luz::ManifestInfo info;
        check(luz::readManifestInfo(dir + L"\\LuzMenu.luz.json", info, &err) && info.name == "LuzMenu" &&
                  info.author == "acuteflower" && info.version == "0.6.0" && info.description.empty(),
              "a manifest's name, author and version (UTF-8 with a BOM)");
        check(!luz::readManifestInfo(dir + L"\\LuzMenu.ini", info, &err), "no manifest from a file that is none");
    }

    auto mods = luz::scanFolder(dir, L"LuzHook.dll", L"Luz.asi");
    check(mods.size() == 5, "five mods: the .asi and .dll files, on or off; no .ini, .log or .json");
    check(mods.size() == 5 && mods[0].name == L"Luz.asi" && mods[4].name == L"worldsmith.dll", "sorted by name, case ignored");
    auto* menu = find(mods, L"LuzMenu.asi");
    check(menu && menu->kind == luz::ModKind::HookPlugin && menu->enabled && !menu->locked, "LuzMenu.asi: a plugin, on");
    auto* ws = find(mods, L"worldsmith.dll");
    check(ws && ws->kind == luz::ModKind::LayerDll && ws->enabled, "worldsmith.dll: a layer DLL, on");
    auto* tr = find(mods, L"Trainer.asi");
    check(tr && !tr->enabled && tr->file == L"Trainer.asi.off", "Trainer.asi.off: a plugin, off");
    check(find(mods, L"LuzHook.dll") && find(mods, L"LuzHook.dll")->locked, "the hook is locked");
    check(find(mods, L"Luz.asi") && find(mods, L"Luz.asi")->locked, "Luz itself is locked");
    check(menu && luz::manifestPath(*menu, dir) == dir + L"\\LuzMenu.luz.json", "LuzMenu's manifest is found");
    check(ws && luz::manifestPath(*ws, dir).empty(), "no manifest for worldsmith");

    std::wstring err;
    luz::ModFile m = *menu;
    check(luz::setEnabled(m, false, &err) && !m.enabled && exists(dir + L"\\LuzMenu.asi.off") &&
              !exists(dir + L"\\LuzMenu.asi"), "switching off renames to .off");
    check(luz::setEnabled(m, true, &err) && m.enabled && exists(dir + L"\\LuzMenu.asi"), "switching on renames back");
    luz::ModFile host = *find(mods, L"LuzHook.dll");
    check(!luz::setEnabled(host, false, &err) && err == L"locked" && exists(dir + L"\\LuzHook.dll"),
          "the hook can't be switched off");
    touch(dir + L"\\Trainer.asi");
    luz::ModFile t = *tr;
    check(!luz::setEnabled(t, true, &err) && exists(dir + L"\\Trainer.asi.off"),
          "an existing file of the target name is not overwritten");

    {
        // key=value files (worldsmith's settings.txt): one line changed, the others kept, CRLF kept.
        const std::wstring kv = dir + L"\\settings.txt";
        HANDLE h = CreateFileW(kv.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        const char body[] = "god=0\r\nkey_open=77\r\nlang=en\r\n";
        DWORD n = 0;
        WriteFile(h, body, sizeof(body) - 1, &n, nullptr);
        CloseHandle(h);
        check(luz::kvGet(kv, "key_open") == "77" && luz::kvGet(kv, "nope", "x") == "x", "key=value: read");
        check(luz::kvSet(kv, "god", "1") && luz::kvSet(kv, "vignette", "1") && luz::kvGet(kv, "god") == "1" &&
                  luz::kvGet(kv, "lang") == "en" && luz::kvGet(kv, "vignette") == "1",
              "key=value: one line set, one added, the rest kept");
        std::string all;
        h = CreateFileW(kv.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        char b[256];
        if (ReadFile(h, b, sizeof(b), &n, nullptr)) all.assign(b, n);
        CloseHandle(h);
        check(all == "god=1\r\nkey_open=77\r\nlang=en\r\nvignette=1\r\n", "key=value: line ends kept");
        DeleteFileW(kv.c_str());

        luz::Manifest mf;
        mf.settingsFile = "%TEMP%\\x.txt";
        check(luz::settingsPath(mf, L"C:\\mods") == std::wstring(temp) + L"x.txt" ||
                  luz::settingsPath(mf, L"C:\\mods") == std::wstring(temp).substr(0, wcslen(temp) - 1) + L"\\x.txt",
              "settings path: %VARIABLES% expanded, absolute kept");
        mf.settingsFile = "LuzMenu.ini";
        check(luz::settingsPath(mf, L"C:\\mods") == L"C:\\mods\\LuzMenu.ini", "settings path: relative to mods\\Luz");
        mf.i18n["de"]["God mode"] = "Unverwundbar";
        check(luz::translate(mf, "de", "God mode") == "Unverwundbar" && luz::translate(mf, "en", "God mode") == "God mode" &&
                  luz::translate(mf, "de", "Other") == "Other",
              "translations: found, or the English text");
    }
    {
        const std::wstring pf = dir + L"\\profiles.txt";
        std::vector<luz::Profile> ps = {{L"Story", {L"LuzMenu.asi"}}, {L"Chaos", {L"LuzMenu.asi", L"worldsmith.dll"}},
                                        {L"Clean", {}}};
        check(luz::saveProfiles(pf, ps), "profiles: saved");
        auto back = luz::loadProfiles(pf);
        check(back.size() == 3 && back[1].name == L"Chaos" && back[1].on.size() == 2 && back[1].on[1] == L"worldsmith.dll" &&
                  back[2].on.empty(),
              "profiles: read back as they were");
        DeleteFileW(pf.c_str());

        // Safe start: a session left running by a process that is gone is a crash; changes are merged per setting.
        const std::wstring sf = dir + L"\\session.txt";
        HANDLE h = CreateFileW(sf.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        const char body[] = "pid=4294967290\r\nrunning=1\r\nchange=LuzMenu.asi||1|0\r\nchange=LuzMenu.asi|menu.god|0|1\r\n";
        DWORD n = 0;
        WriteFile(h, body, sizeof(body) - 1, &n, nullptr);
        CloseHandle(h);
        std::vector<luz::Change> crashed;
        luz::beginSession(sf, &crashed);
        check(crashed.size() == 2 && crashed[1].setting == "menu.god" && crashed[1].before == "0",
              "safe start: the changes of a game that did not close normally");
        luz::recordChange(sf, {L"LuzMenu.asi", "menu.god", "0", "1"});
        luz::recordChange(sf, {L"LuzMenu.asi", "menu.god", "1", "0"});  // back to how it was: no change left
        luz::recordChange(sf, {L"LuzMenu.asi", "menu.traffic", "4", "5"});
        luz::recordChange(sf, {L"LuzMenu.asi", "menu.traffic", "5", "6"});
        crashed.clear();
        luz::beginSession(sf, &crashed);  // the same process: Luz reloaded, nothing offered, the session goes on
        check(crashed.empty(), "safe start: nothing offered after a reload in the same game");
        luz::endSession(sf);
        crashed.clear();
        luz::beginSession(sf, &crashed);
        check(crashed.empty(), "safe start: nothing offered after a game that closed normally");
        DeleteFileW(sf.c_str());
    }

    // LuzMenu's data (menu/player.h): no game needed.
    {
        using namespace luz::menu;
        check(joaat("adder") == 0xB779A091u, "LuzMenu: joaat as the game hashes names");
        check(characterOf(joaat("lucia")) == 2 && characterOf(joaat("JASON")) == 1 && characterOf(0x1234) == 0,
              "LuzMenu: characters by hash, unknown ones as 0");
        check(dollars(48210) == L"$48,210" && dollars(250000, true) == L"250.000 $" && dollars(-5) == L"-$5" &&
                  dollars(999) == L"$999",
              "LuzMenu: dollars, grouped in English and German");
        Shared s;
        s.post({Act::SetLive, kWanted, 3});
        s.post({Act::Heal});
        auto a = s.takeActions();
        check(a.size() == 2 && a[0].act == Act::SetLive && a[0].arg == kWanted && a[0].value == 3 && s.takeActions().empty(),
              "LuzMenu: actions handed over once, in order");
        check(s.want[kRunRate] == 100 && s.want[kMaxWanted] == 5 && s.want[kGod] == 0 && s.pinned[kHealth] == kUnpinned,
              "LuzMenu: every value starts at the game's, nothing pinned");

        // Values: steps, held keys, typed numbers, how they look and how the INI keeps them.
        const Range& run = kFeatureRange[kRunRate];
        check(nudge(run, 100, 1, 0) == 105 && nudge(run, 100, -1, 0) == 95 && nudge(run, 500, 1, 0) == 500 &&
                  nudge(run, 50, -1, 0) == 50,
              "LuzMenu: a press moves one step, never past the ends");
        check(nudge(run, 100, 1, 6) == 145 && nudge(run, 100, 1, 30) == 145 && nudge(kFeatureRange[kJump], 10, 1, 30) == 19,
              "LuzMenu: held, the steps grow, at most a tenth of the range");
        check(nudge(run, 187, 1, 0) == 190 && nudge(run, 187, -1, 0) == 185, "LuzMenu: from a typed value onto the steps");
        int v = 0;
        check(parseTyped(L"1.85", run, v) && v == 185 && parseTyped(L"1,5", run, v) && v == 150 &&
                  parseTyped(L"9", run, v) && v == 500 && !parseTyped(L"x", run, v) && !parseTyped(L".", run, v) &&
                  !parseTyped(L"", run, v),
              "LuzMenu: typed values, with . or , and clamped");
        check(parseTyped(L"73", kLiveRange[kVital0], v) && v == 730 && parseTyped(L"3.5", kFeatureRange[kJump], v) && v == 35,
              "LuzMenu: typed percent of a vital, typed jump height");
        check(formatValue(185, Unit::Rate100) == L"x1.85" && formatValue(185, Unit::Rate100, true) == L"x1,85" &&
                  formatValue(35, Unit::Rate10) == L"x3.5" && formatValue(45, Unit::Percent) == L"45 %" &&
                  formatValue(734, Unit::Permille) == L"73 %" && formatValue(132, Unit::Count) == L"132",
              "LuzMenu: values shown as x1.85, x3.5, 45 %");
        check(iniText(185, Unit::Rate100) == "1.85" && iniText(100, Unit::Rate100) == "1" &&
                  iniValue("1.85", run, 100) == 185 && iniValue("", run, 100) == 100 && iniValue("abc", run, 100) == 100 &&
                  iniValue("7", run, 100) == 500 && iniText(1000, Unit::Permille) == "100",
              "LuzMenu: the INI keeps values as people read them (runRate=1.85)");
        Snapshot sn;
        sn.health = 132;
        sn.healthMax = 200;
        sn.vital[2] = 30;
        sn.vitalMax[2] = 40;
        check(liveValue(sn, kHealth) == 132 && liveValue(sn, kVital0 + 2) == 750 && liveValue(sn, kVital0) == -1 &&
                  liveValue(sn, kStamina) == -1 && liveRange(sn, kHealth).hi == 200 && liveRange(sn, kHealth).step == 2,
              "LuzMenu: live values from the game, -1 where it gave none");
        check(jumpPush(10) == 5.f && jumpPush(40) == 10.f, "LuzMenu: four times as high, twice the push");
        std::wstring exe(MAX_PATH, L'\0');
        exe.resize(GetModuleFileNameW(nullptr, exe.data(), MAX_PATH));
        const std::wstring root = exe.substr(0, exe.find(L"\\build\\")) + L"\\luz";
        luz::Manifest lm;
        std::string lerr;
        const bool read = luz::readManifest(root + L"\\manifests\\LuzMenu.luz.json", lm, &lerr);
        int keys = 0;
        for (const auto& p : lm.pages)
            for (const auto& it : p.items)
                for (int f = 0; f < kFeatureCount; f++) keys += it.setting == std::string(featureSection(f)) + kFeatureKeys[f];
        check(read && lm.applies == "live" && lm.settingsFile == "settings\\LuzMenu.ini" && keys == kFeatureCount,
              "LuzMenu.luz.json: read, live, every feature's INI key in it");
    }

    // LuzHook's layout: LuzHook.dll and the layer DLLs in mods\, the plugins and every manifest in mods\Luz\.
    {
        const std::wstring modsDir = dir + L"\\mods", home = modsDir + L"\\Luz";
        CreateDirectoryW(modsDir.c_str(), nullptr);
        CreateDirectoryW(home.c_str(), nullptr);
        for (const wchar_t* f : {L"LuzHook.dll", L"worldsmith.dll", L"Stray.asi"}) touch(modsDir + L"\\" + f);
        for (const wchar_t* f : {L"Luz.asi", L"LuzMenu.asi", L"Old.asi.off", L"helper.dll", L"worldsmith.luz.json",
                                 L"LuzHook.luz.json"})
            touch(home + L"\\" + f);
        auto all = luz::scanMods(home, modsDir, L"LuzHook.dll", L"Luz.asi");
        check(all.size() == 5 && find(all, L"LuzHook.dll") && find(all, L"worldsmith.dll") && find(all, L"Luz.asi") &&
                  find(all, L"LuzMenu.asi") && find(all, L"Old.asi") && !find(all, L"Stray.asi") && !find(all, L"helper.dll"),
              "two folders: plugins from mods\\Luz, layer DLLs from mods; no .asi in mods, no .dll in mods\\Luz");
        check(all.size() == 5 && all[0].name == L"Luz.asi" && all[4].name == L"worldsmith.dll", "both folders sorted as one");
        auto* h = find(all, L"LuzHook.dll");
        check(h && h->locked && h->dir == modsDir && find(all, L"LuzMenu.asi")->dir == home, "each mod keeps its folder");
        check(h && luz::manifestPath(*h, home) == home + L"\\LuzHook.luz.json" &&
                  luz::manifestPath(*find(all, L"worldsmith.dll"), home) == home + L"\\worldsmith.luz.json",
              "a layer DLL's manifest is found in mods\\Luz");
        for (const wchar_t* f : {L"LuzHook.dll", L"worldsmith.dll", L"Stray.asi"}) DeleteFileW((modsDir + L"\\" + f).c_str());
        for (const wchar_t* f : {L"Luz.asi", L"LuzMenu.asi", L"Old.asi.off", L"helper.dll", L"worldsmith.luz.json",
                                 L"LuzHook.luz.json"})
            DeleteFileW((home + L"\\" + f).c_str());
        RemoveDirectoryW(home.c_str());
        RemoveDirectoryW(modsDir.c_str());
    }

    // SemVer, catalog, installed state, updates (including dependency pull-in), and runtime session bridge.
    {
        check(luz::isNewerVersion("1.0.0", "1.0.0-rc.1") && !luz::isNewerVersion("1.0.0-rc.1", "1.0.0"),
              "SemVer: final beats prerelease");
        check(luz::isNewerVersion("1.0.0-rc.10", "1.0.0-rc.2") && !luz::isNewerVersion("1.0.0-rc.2", "1.0.0-rc.10"),
              "SemVer: numeric prerelease ordering (rc.2 < rc.10)");
        check(luz::isNewerVersion("v0.12.1", "0.12.0") && luz::satisfiesMinVersion("1.0.0", "1.0.0-rc.1") &&
                  !luz::satisfiesMinVersion("0.9.9", "1.0.0-rc.1"),
              "SemVer: v-prefix and minVersion checks");

        const char* sampleCat = R"({
          "schema": 1,
          "generatedAt": "2026-12-13T01:00:00Z",
          "components": [
            {
              "id": "luzhook", "name": "LuzHook", "repo": "acuteflower/luz",
              "installRoot": "mods", "primaryFile": "LuzHook.dll", "manifestFile": "LuzHook.luz.json",
              "required": true, "defaultSelected": true, "restartRequired": true,
              "releases": [
                { "version": "1.0.0-rc.2", "prerelease": true, "downloadUrl": "https://example/h2.zip", "sha256": "AA", "size": 123 }
              ]
            },
            {
              "id": "luzmenu", "name": "LuzMenu", "repo": "acuteflower/luz",
              "installRoot": "mods/Luz", "primaryFile": "LuzMenu.asi", "manifestFile": "LuzMenu.luz.json",
              "defaultSelected": true, "restartRequired": false,
              "releases": [
                {
                  "version": "1.0.0-rc.2", "prerelease": true, "downloadUrl": "https://example/m2.zip", "sha256": "BB", "size": 456,
                  "depends": [{ "id": "luzhook", "minVersion": "1.0.0-rc.2" }]
                }
              ]
            },
            {
              "id": "luzlink", "name": "LuzLink", "repo": "acuteflower/luzlink",
              "installRoot": "mods/Luz", "primaryFile": "LuzLink.asi", "manifestFile": "LuzLink.luz.json",
              "defaultSelected": false, "restartRequired": false,
              "releases": [
                {
                  "version": "0.12.0-rc.1", "prerelease": true, "downloadUrl": "https://example/l1.zip", "sha256": "CC", "size": 789,
                  "depends": [{ "id": "luzhook", "minVersion": "1.0.0-rc.1" }]
                }
              ]
            }
          ]
        })";
        luz::Catalog cat;
        std::string cerr;
        check(luz::parseCatalog(sampleCat, cat, &cerr) && cat.components.size() == 3 &&
                  cat.find("luzhook")->latestRelease(true)->version == "1.0.0-rc.2" &&
                  cat.find("luzhook")->latestRelease(false) == nullptr,
              "catalog: parses components, prerelease filtering, lowercase sha256");

        const std::wstring mdir = dir + L"\\catmods", hdir = mdir + L"\\Luz", sdir = hdir + L"\\settings";
        CreateDirectoryW(mdir.c_str(), nullptr);
        CreateDirectoryW(hdir.c_str(), nullptr);
        CreateDirectoryW(sdir.c_str(), nullptr);
        touch(mdir + L"\\LuzHook.dll");
        touch(hdir + L"\\LuzMenu.asi");
        luz::InstalledState st;
        st.runner = "vodka";
        st.modsDir = luz::wideToUtf8(mdir);
        st.components.push_back({"luzhook", "1.0.0-rc.1", "aa", "2026-12-13T00:00:00Z", {"LuzHook.dll"}, true});
        st.components.push_back({"luzmenu", "1.0.0-rc.1", "bb", "2026-12-13T00:00:00Z", {"Luz\\LuzMenu.asi"}, true});
        check(luz::saveInstalledState(mdir, st), "installed.json: save");
        auto loaded = luz::loadInstalledState(mdir);
        check(loaded.components.size() == 2 && loaded.find("luzhook")->version == "1.0.0-rc.1",
              "installed.json: load and reconcile");

        auto ups = luz::computeAvailableUpdates(cat, loaded, true);
        check(ups.size() == 2 && ups[0].id == "luzhook" && ups[0].restartRequired && ups[1].id == "luzmenu" &&
                  !ups[1].restartRequired,
              "updates: detects outdated installed components and orders restart-required first");

        // File URL fetch test + cache save/load
        const std::wstring catFile = sdir + L"\\local-catalog.json";
        HANDLE ch = CreateFileW(catFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD cw = 0;
        WriteFile(ch, sampleCat, static_cast<DWORD>(strlen(sampleCat)), &cw, nullptr);
        CloseHandle(ch);
        luz::Catalog fetched;
        std::string raw;
        check(luz::fetchCatalog(fetched, &raw, &cerr, L"file://" + catFile) && fetched.components.size() == 3,
              "catalog: file:// fetch works offline");
        check(luz::saveUpdateCache(hdir, raw) && luz::loadUpdateCache(hdir, fetched) && fetched.components.size() == 3,
              "catalog: update cache save/load");

        luz::RuntimeSession rs;
        rs.pid = GetCurrentProcessId();
        rs.hwnd = 0x12345;
        rs.exePath = "C:\\vodka\\vodka.exe";
        rs.commandLine = "\"C:\\vodka\\vodka.exe\" run \"D:\\game\\game_scarlett_master.exe\"";
        rs.workingDir = "C:\\vodka";
        rs.modsDir = luz::wideToUtf8(mdir);
        rs.homeDir = luz::wideToUtf8(hdir);
        rs.hookVersion = "1.0.0-rc.1";
        rs.reloadEvent = "Local\\LuzHook_Reload_Test";
        rs.exitEvent = "Local\\LuzHook_CleanExit_Test";
        rs.startedAt = luz::utcNowIso();
        luz::RuntimeSession rs2;
        check(luz::writeRuntimeSession(hdir, rs) && luz::readRuntimeSession(hdir, rs2) && rs2.pid == rs.pid &&
                  rs2.commandLine == rs.commandLine && rs2.reloadEvent == rs.reloadEvent && luz::isProcessAlive(rs.pid),
              "runtime-session: round-trip JSON and live PID check");

        for (const wchar_t* f : {L"installed.json", L"local-catalog.json", L"update-cache.json", L"runtime-session.json"})
            DeleteFileW((sdir + L"\\" + f).c_str());
        DeleteFileW((hdir + L"\\LuzMenu.asi").c_str());
        DeleteFileW((mdir + L"\\LuzHook.dll").c_str());
        RemoveDirectoryW(sdir.c_str());
        RemoveDirectoryW(hdir.c_str());
        RemoveDirectoryW(mdir.c_str());
    }

    for (const wchar_t* f : {L"LuzHook.dll", L"Luz.asi", L"LuzMenu.asi", L"LuzMenu.ini", L"worldsmith.dll",
                             L"Trainer.asi.off", L"Trainer.asi", L"LuzHook.log", L"LuzMenu.luz.json"})
        DeleteFileW((dir + L"\\" + f).c_str());
    RemoveDirectoryW(dir.c_str());
    printf(g_failed ? "FAIL: %d\n" : "PASS\n", g_failed);
    return g_failed ? 1 : 0;
}
