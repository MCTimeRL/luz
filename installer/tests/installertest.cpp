// Offline unit + E2E test suite for LuzInstaller core engine (detection, dependencies, SHA-256, miniz ZIP,
// path-traversal protection, ViceHook migration, transactional install/update/uninstall, pending stage, and IPC events).
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "core/catalog.h"
#include "core/json.h"
#include "core/deps.h"
#include "core/detect.h"
#include "core/download.h"
#include "core/engine.h"
#include "core/game_bridge.h"
#include "miniz.h"

namespace {

namespace fs = std::filesystem;
int g_failed = 0;

void check(bool ok, const char* what) {
    printf("%s %s\n", ok ? "pass" : "FAIL", what);
    if (!ok) ++g_failed;
}

bool writeText(const std::wstring& path, const std::string& body) {
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    const BOOL ok = WriteFile(h, body.data(), static_cast<DWORD>(body.size()), &w, nullptr) && w == body.size();
    CloseHandle(h);
    return ok != FALSE;
}

std::string readText(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER sz{};
    GetFileSizeEx(h, &sz);
    std::string out(static_cast<size_t>(sz.QuadPart), '\0');
    DWORD got = 0;
    if (!out.empty()) ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr);
    CloseHandle(h);
    out.resize(got);
    return out;
}

bool makeZip(const std::wstring& zipPath, const std::vector<std::pair<std::string, std::string>>& entries) {
    mz_zip_archive z{};
    if (!mz_zip_writer_init_heap(&z, 0, 0)) return false;
    for (const auto& [name, content] : entries) {
        if (!mz_zip_writer_add_mem(&z, name.c_str(), content.data(), content.size(),
                                   static_cast<mz_uint>(MZ_DEFAULT_COMPRESSION))) {
            mz_zip_writer_end(&z);
            return false;
        }
    }
    void* buf = nullptr;
    size_t sz = 0;
    const bool ok = mz_zip_writer_finalize_heap_archive(&z, &buf, &sz) != 0;
    mz_zip_writer_end(&z);
    if (!ok || !buf) return false;
    const bool wrote = writeText(zipPath, std::string(static_cast<const char*>(buf), sz));
    mz_free(buf);
    return wrote;
}

bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

}  // namespace

int main() {
    using namespace luz;
    using namespace luz::inst;

    wchar_t tmpBuf[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmpBuf);
    const std::wstring root = std::wstring(tmpBuf) + L"luz-installertest-" + std::to_wstring(GetCurrentProcessId());
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);

    // 1. AmericasLauncher config.json + VODKA auto-detection & missing mods\ auto-creation detection.
    {
        const std::wstring fakeLocal = root + L"\\LocalApp";
        const std::wstring fakeVodka = fakeLocal + L"\\AmericasLauncher\\sources\\vodka\\target\\release\\vodka.exe";
        const std::wstring fakeGame = root + L"\\GTA6\\game\\game_scarlett_master.exe";
        const std::wstring fakeAlExe = root + L"\\GTA6\\AmericasLauncher.exe";
        writeText(fakeVodka, "vodka-stub");
        writeText(fakeGame, "game-stub");
        writeText(fakeAlExe, "launcher-stub");
        const std::wstring alCfg = fakeLocal + L"\\AmericasLauncher\\config.json";
        const std::string cfgJson = "{\n  \"GameFolder\": " + jsonQuote(wideToUtf8(root + L"\\GTA6\\game")) +
                                    ",\n  \"GameExe\": " + jsonQuote(wideToUtf8(fakeGame)) +
                                    ",\n  \"SelectedRunnerId\": \"vodka\",\n  \"VodkaRoot\": \"\"\n}\n";
        writeText(alCfg, cfgJson);

        DetectedSetup s;
        check(parseAmericasLauncherConfig(alCfg, fakeLocal, s), "detect: parses AmericasLauncher config.json");
        refreshSetupStatus(s);
        check(s.vodkaFound && s.vodkaExe == fakeVodka && s.gameFound && s.gameExe == fakeGame &&
                  s.americasLauncherExe == fakeAlExe,
              "detect: resolves vodka.exe, game_scarlett_master.exe, and AmericasLauncher.exe");
        check(!s.modsExists && s.modsDir == fakeLocal + L"\\AmericasLauncher\\sources\\vodka\\target\\release\\mods",
              "detect: derives <vodka>\\mods and flags auto-creation when missing");
    }

    // 2. SHA-256 + miniz ZIP extraction + path-traversal rejection.
    {
        const std::wstring sampleFile = root + L"\\hello.txt";
        writeText(sampleFile, "hello luz");
        std::string hex;
        check(sha256File(sampleFile, hex) &&
                  hex == "44057fa512c685a1a69419de9bcbe83fad152243871b9ebb6780a726a9304f72",
              "crypto: Windows CNG SHA-256 matches known vector");

        const std::wstring evilZip = root + L"\\evil.zip";
        makeZip(evilZip, {{"../escape.txt", "bad"}});
        std::vector<std::string> outFiles;
        std::string err;
        check(!extractZipToDir(evilZip, root + L"\\out", false, {}, outFiles, &err) &&
                  err.find("unsafe path") != std::string::npos,
              "zip: rejects path traversal (../)");
    }

    // 3. Build local component zips (v1 and v2) and test strict dependency graph + full E2E engine.
    {
        const std::wstring pkgDir = root + L"\\pkgs";
        const std::wstring hook1 = pkgDir + L"\\LuzHook-1.zip";
        const std::wstring hook2 = pkgDir + L"\\LuzHook-2.zip";
        const std::wstring luz1 = pkgDir + L"\\Luz-1.zip";
        const std::wstring menu1 = pkgDir + L"\\LuzMenu-1.zip";
        const std::wstring menu2 = pkgDir + L"\\LuzMenu-2.zip";
        const std::wstring link1 = pkgDir + L"\\LuzLink-1.zip";

        makeZip(hook1, {{"mods/LuzHook.dll", "hook-v1"},
                        {"mods/Luz/LuzHook.luz.json", "{\"luz\":1,\"name\":\"LuzHook\",\"version\":\"1.0.0-rc.1\"}"}});
        makeZip(hook2, {{"mods/LuzHook.dll", "hook-v2"},
                        {"mods/Luz/LuzHook.luz.json", "{\"luz\":1,\"name\":\"LuzHook\",\"version\":\"1.0.0-rc.2\"}"}});
        makeZip(luz1, {{"mods/Luz/Luz.asi", "luz-v1"}, {"mods/Luz/settings/Luz.ini", "should-not-overwrite"}});
        makeZip(menu1, {{"mods/Luz/LuzMenu.asi", "menu-v1"},
                        {"mods/Luz/LuzMenu.luz.json", "{\"luz\":1,\"name\":\"LuzMenu\",\"version\":\"1.0.0-rc.1\"}"}});
        makeZip(menu2, {{"mods/Luz/LuzMenu.asi", "menu-v2"},
                        {"mods/Luz/LuzMenu.luz.json", "{\"luz\":1,\"name\":\"LuzMenu\",\"version\":\"1.0.0-rc.2\"}"}});
        makeZip(link1, {{"mods/Luz/LuzLink.asi", "link-v1"},
                        {"mods/Luz/LuzLink.luz.json", "{\"luz\":1,\"name\":\"LuzLink\",\"version\":\"0.12.0-rc.1\"}"}});

        auto shaOf = [](const std::wstring& p) {
            std::string h;
            sha256File(p, h);
            return h;
        };
        auto urlOf = [](const std::wstring& p) { return "file://" + wideToUtf8(p); };

        // Catalog v1
        const std::string catV1 =
            "{\"schema\":1,\"components\":["
            "{\"id\":\"luzhook\",\"name\":\"LuzHook\",\"installRoot\":\"mods\",\"primaryFile\":\"LuzHook.dll\","
            "\"manifestFile\":\"LuzHook.luz.json\",\"required\":true,\"defaultSelected\":true,\"restartRequired\":true,"
            "\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(hook1)) +
            ",\"sha256\":" + jsonQuote(shaOf(hook1)) + ",\"size\":10}]},"
            "{\"id\":\"luz\",\"name\":\"Luz\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"Luz.asi\","
            "\"defaultSelected\":true,\"restartRequired\":false,"
            "\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(luz1)) +
            ",\"sha256\":" + jsonQuote(shaOf(luz1)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.1\"}]}]},"
            "{\"id\":\"luzmenu\",\"name\":\"LuzMenu\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"LuzMenu.asi\","
            "\"manifestFile\":\"LuzMenu.luz.json\",\"defaultSelected\":true,\"restartRequired\":false,"
            "\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(menu1)) +
            ",\"sha256\":" + jsonQuote(shaOf(menu1)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.1\"}]}]},"
            "{\"id\":\"luzlink\",\"name\":\"LuzLink\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"LuzLink.asi\","
            "\"manifestFile\":\"LuzLink.luz.json\",\"defaultSelected\":false,\"restartRequired\":false,"
            "\"releases\":[{\"version\":\"0.12.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(link1)) +
            ",\"sha256\":" + jsonQuote(shaOf(link1)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.1\"}]}]}"
            "]}";

        Catalog c1;
        check(parseCatalog(catV1, c1), "deps: parse catalog v1");

        // Dependency graph checks
        std::set<std::string> selOnlyLink;
        selectWithDependencies(c1, "luzlink", selOnlyLink, true);
        check(selOnlyLink.count("luzlink") && selOnlyLink.count("luzhook") && selOnlyLink.size() == 2,
              "deps: selecting LuzLink automatically pulls required LuzHook");

        auto defSel = defaultSelection(c1, {}, true);
        check(defSel.count("luzhook") && defSel.count("luz") && defSel.count("luzmenu") && !defSel.count("luzlink"),
              "deps: default first-time selection is LuzHook + Luz + LuzMenu (LuzLink optional)");

        std::set<std::string> allSel = {"luzhook", "luz", "luzmenu", "luzlink"};
        auto removedDeps = deselectWithDependents(c1, "luzhook", allSel, true);
        check(removedDeps.size() == 3 && allSel.empty(),
              "deps: deselecting LuzHook cascades to Luz, LuzMenu, and LuzLink");

        // Prepare sandboxed VODKA mods folder with legacy ViceHook.dll and existing user Luz.ini!
        DetectedSetup setup;
        setup.modsDir = root + L"\\vodka\\mods";
        writeText(setup.modsDir + L"\\ViceHook.dll", "old-vicehook");
        writeText(setup.modsDir + L"\\Luz\\settings\\Luz.ini", "user=keep-me\r\n");

        InstalledState instState = loadInstalledState(setup.modsDir);
        InstallPlan p1 = buildPlan(c1, instState, defSel, true, false);
        check(p1.steps.size() == 3 && p1.steps[0].id == "luzhook" && p1.requiresRestart,
              "deps: topological install plan orders LuzHook first");

        EngineResult r1 = executePlan(setup, p1, instState, false, nullptr, nullptr);
        check(r1.ok && exists(setup.modsDir + L"\\LuzHook.dll") && exists(setup.modsDir + L"\\Luz\\Luz.asi") &&
                  exists(setup.modsDir + L"\\Luz\\LuzMenu.asi"),
              "engine: installs LuzHook + Luz + LuzMenu into auto-created layout");
        check(!exists(setup.modsDir + L"\\ViceHook.dll") && !r1.movedLegacyFiles.empty() && !r1.backupFolder.empty() &&
                  exists(r1.backupFolder + L"\\ViceHook.dll"),
              "engine: moves conflicting ViceHook.dll into _before-luzhook-* backup");
        check(readText(setup.modsDir + L"\\Luz\\settings\\Luz.ini") == "user=keep-me\r\n",
              "engine: preserves existing user settings in mods\\Luz\\settings\\");

        // Plugin-only update (LuzMenu 1.0.0-rc.1 -> 1.0.0-rc.2): MUST be hot-reloadable (requiresRestart == false)!
        const std::string catPluginUp =
            "{\"schema\":1,\"components\":["
            "{\"id\":\"luzhook\",\"name\":\"LuzHook\",\"installRoot\":\"mods\",\"primaryFile\":\"LuzHook.dll\","
            "\"required\":true,\"restartRequired\":true,"
            "\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(hook1)) +
            ",\"sha256\":" + jsonQuote(shaOf(hook1)) + ",\"size\":10}]},"
            "{\"id\":\"luz\",\"name\":\"Luz\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"Luz.asi\","
            "\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(luz1)) +
            ",\"sha256\":" + jsonQuote(shaOf(luz1)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.1\"}]}]},"
            "{\"id\":\"luzmenu\",\"name\":\"LuzMenu\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"LuzMenu.asi\","
            "\"releases\":[{\"version\":\"1.0.0-rc.2\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(menu2)) +
            ",\"sha256\":" + jsonQuote(shaOf(menu2)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.1\"}]}]}"
            "]}";
        Catalog cUp;
        parseCatalog(catPluginUp, cUp);
        InstallPlan pUp = buildPlan(cUp, instState, defSel, true, true);
        check(pUp.steps.size() == 1 && pUp.steps[0].id == "luzmenu" && pUp.steps[0].action == PlanAction::Update &&
                  !pUp.requiresRestart && pUp.canHotReload,
              "deps: plugin-only update flags canHotReload=true and requiresRestart=false");

        EngineResult rUp = executePlan(setup, pUp, instState, false, nullptr, nullptr);
        check(rUp.ok && rUp.touchedPlugins && !rUp.touchedHook &&
                  readText(setup.modsDir + L"\\Luz\\LuzMenu.asi") == "menu-v2",
              "engine: updates LuzMenu.asi cleanly in place");

        // Dependency minVersion escalation: LuzMenu 1.0.0-rc.2 requiring LuzHook >= 1.0.0-rc.2 pulls LuzHook update!
        const std::string catHookUp =
            "{\"schema\":1,\"components\":["
            "{\"id\":\"luzhook\",\"name\":\"LuzHook\",\"installRoot\":\"mods\",\"primaryFile\":\"LuzHook.dll\","
            "\"required\":true,\"restartRequired\":true,"
            "\"releases\":[{\"version\":\"1.0.0-rc.2\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(hook2)) +
            ",\"sha256\":" + jsonQuote(shaOf(hook2)) + ",\"size\":10}]},"
            "{\"id\":\"luzlink\",\"name\":\"LuzLink\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"LuzLink.asi\","
            "\"releases\":[{\"version\":\"0.12.0-rc.1\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(link1)) +
            ",\"sha256\":" + jsonQuote(shaOf(link1)) + ",\"size\":10,\"depends\":[{\"id\":\"luzhook\",\"minVersion\":\"1.0.0-rc.2\"}]}]}"
            "]}";
        Catalog cHookUp;
        parseCatalog(catHookUp, cHookUp);
        std::set<std::string> wantLink = {"luzlink"};
        InstallPlan pEsc = buildPlan(cHookUp, instState, wantLink, true, false);
        check(pEsc.steps.size() >= 2 && pEsc.steps[0].id == "luzhook" && pEsc.steps[0].action == PlanAction::Update &&
                  pEsc.steps[1].id == "luzlink" && pEsc.requiresRestart,
              "deps: installing LuzLink requiring newer LuzHook automatically upgrades LuzHook first");

        // Staged pending-on-exit hook update test.
        const std::wstring stageDir = root + L"\\pending";
        std::string serr;
        check(stagePendingPlan(stageDir, setup, pEsc, nullptr, nullptr, &serr),
              "engine: stagePendingPlan downloads & verifies packages");
        EngineResult rApply = applyStagedPlan(stageDir);
        check(rApply.ok && rApply.touchedHook && readText(setup.modsDir + L"\\LuzHook.dll") == "hook-v2" &&
                  exists(setup.modsDir + L"\\Luz\\LuzLink.asi") && !exists(stageDir),
              "engine: applyStagedPlan extracts staged LuzHook + LuzLink and cleans stage folder");

        // SHA-256 mismatch rejection test.
        const std::string catBadSha =
            "{\"schema\":1,\"components\":["
            "{\"id\":\"luzmenu\",\"name\":\"LuzMenu\",\"installRoot\":\"mods/Luz\",\"primaryFile\":\"LuzMenu.asi\","
            "\"releases\":[{\"version\":\"1.0.0-rc.3\",\"prerelease\":true,\"downloadUrl\":" + jsonQuote(urlOf(menu2)) +
            ",\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\",\"size\":10}]}"
            "]}";
        Catalog cBad;
        parseCatalog(catBadSha, cBad);
        auto loadedNow = loadInstalledState(setup.modsDir);
        InstallPlan pBad = buildPlan(cBad, loadedNow, {"luzmenu"}, true, true);
        EngineResult rBad = executePlan(setup, pBad, loadedNow, false, nullptr, nullptr);
        check(!rBad.ok && rBad.error.find("SHA-256 mismatch") != std::string::npos,
              "engine: rejects package with SHA-256 mismatch before mutating mods");

        // Uninstall LuzLink (leaves LuzHook, Luz, LuzMenu, and user settings intact).
        std::set<std::string> withoutLink = {"luzhook", "luz", "luzmenu"};
        InstallPlan pRm = buildPlan(c1, loadedNow, withoutLink, true, false);
        EngineResult rRm = executePlan(setup, pRm, loadedNow, false, nullptr, nullptr);
        check(rRm.ok && !exists(setup.modsDir + L"\\Luz\\LuzLink.asi") &&
                  exists(setup.modsDir + L"\\LuzHook.dll") &&
                  readText(setup.modsDir + L"\\Luz\\settings\\Luz.ini") == "user=keep-me\r\n",
              "engine: uninstalls single plugin cleanly while preserving base and settings");
    }

    // 4. Live game IPC hot-reload & clean-exit event test.
    {
        const uint32_t pid = GetCurrentProcessId();
        const std::wstring reloadName = L"Local\\LuzHook_Reload_" + std::to_wstring(pid);
        HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, reloadName.c_str());
        const std::wstring mdir = root + L"\\ipc\\mods";
        RuntimeSession rs;
        rs.pid = pid;
        rs.reloadEvent = wideToUtf8(reloadName);
        writeRuntimeSession(mdir + L"\\Luz", rs);
        LiveGame live = findLiveGame(mdir, pid);
        check(live.running && live.hasSession && live.pid == pid, "bridge: finds live session from runtime-session.json");
        check(triggerHotReload(live, mdir) && WaitForSingleObject(ev, 200) == WAIT_OBJECT_0 &&
                  exists(mdir + L"\\Luz\\settings\\.reload-request"),
              "bridge: signals Local\\LuzHook_Reload_<pid> event and writes fallback marker");
        if (ev) CloseHandle(ev);
    }

    fs::remove_all(root, ec);
    printf(g_failed ? "FAIL: %d\n" : "PASS\n", g_failed);
    return g_failed ? 1 : 0;
}
