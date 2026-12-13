// LuzInstaller.exe entry point: handles CLI modes (--from-game, --auto-update, --wait-apply,
// --finish-self-update, --uninstall-self, --install-all, --update-all, --status) and launches the native Direct2D GUI.
#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "core/catalog.h"
#include "core/deps.h"
#include "core/detect.h"
#include "core/engine.h"
#include "core/game_bridge.h"
#include "core/self_install.h"
#include "ui/app.h"

namespace {

using namespace luz;
using namespace luz::inst;

std::wstring argValue(const std::vector<std::wstring>& args, const wchar_t* flag) {
    for (size_t i = 0; i + 1 < args.size(); ++i)
        if (_wcsicmp(args[i].c_str(), flag) == 0) return args[i + 1];
    return {};
}

bool hasFlag(const std::vector<std::wstring>& args, const wchar_t* flag) {
    for (const auto& a : args)
        if (_wcsicmp(a.c_str(), flag) == 0) return true;
    return false;
}

int runHeadlessCli(const std::vector<std::wstring>& args) {
    const std::wstring modsOverride = argValue(args, L"--mods");
    const std::wstring catalogOverride = argValue(args, L"--catalog");
    const bool includePre = !hasFlag(args, L"--stable");

    InstallerConfig cfg;
    const bool hasCfg = loadInstallerConfig(cfg);
    DetectedSetup setup = detectVodkaSetup(hasCfg ? &cfg : nullptr, modsOverride);
    InstalledState installed = loadInstalledState(setup.modsDir);

    if (hasFlag(args, L"--status")) {
        AttachConsole(ATTACH_PARENT_PROCESS);
        FILE* f = nullptr;
        freopen_s(&f, "CONOUT$", "w", stdout);
        printf("LuzInstaller %s\n", kInstallerVersion);
        printf("VODKA: %s\n", wideToUtf8(setup.vodkaExe).c_str());
        printf("Game:  %s\n", wideToUtf8(setup.gameDir).c_str());
        printf("Mods:  %s (%s)\n", wideToUtf8(setup.modsDir).c_str(), setup.modsExists ? "exists" : "auto-create");
        for (const auto& c : installed.components) printf("  installed: %s %s\n", c.id.c_str(), c.version.c_str());
        return 0;
    }

    Catalog cat;
    std::string raw, err;
    if (!fetchCatalog(cat, &raw, &err, catalogOverride, 10000)) return 10;

    std::set<std::string> desired;
    if (hasFlag(args, L"--install-all")) {
        for (const auto& c : cat.components)
            if (c.installRoot != "installer") selectWithDependencies(cat, c.id, desired, includePre);
    } else if (hasFlag(args, L"--install-default")) {
        desired = defaultSelection(cat, {}, includePre);
    } else if (hasFlag(args, L"--update-all")) {
        for (const auto& ic : installed.components) selectWithDependencies(cat, ic.id, desired, includePre);
    } else {
        return 0;
    }

    const bool onlyUpdates = hasFlag(args, L"--update-all");
    InstallPlan plan = buildPlan(cat, installed, desired, includePre, onlyUpdates);
    if (!plan.error.empty()) return 11;
    if (plan.steps.empty()) return 0;

    EngineResult res = executePlan(setup, plan, installed, false, nullptr, nullptr);
    if (!res.ok) return 12;

    if (!hasFlag(args, L"--no-self-install")) {
        ensureSelfInstalled(false, nullptr);
        saveRegistrySetupPaths(setup.modsDir, setup.gameDir, setup.vodkaExe);
    }
    const LiveGame live = findLiveGame(setup.modsDir, static_cast<uint32_t>(_wtoi(argValue(args, L"--pid").c_str())));
    if (live.running && res.touchedPlugins && !res.touchedHook) {
        triggerHotReload(live, setup.modsDir);
    }
    return 0;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int nCmdShow) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    if (argv) LocalFree(argv);

    // 1. Cleanup old temp EXE after self-update.
    if (const std::wstring clean = argValue(args, L"--cleanup-file"); !clean.empty()) {
        for (int i = 0; i < 10; ++i) {
            if (DeleteFileW(clean.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND) break;
            Sleep(150);
        }
    }

    // 2. Finish self-update mode.
    if (hasFlag(args, L"--finish-self-update")) {
        const std::wstring target = argValue(args, L"--target");
        const uint32_t oldPid = static_cast<uint32_t>(_wtoi(argValue(args, L"--pid").c_str()));
        const bool ok = !target.empty() && finishSelfUpdate(target, oldPid);
        CoUninitialize();
        return ok ? 0 : 1;
    }

    // 3. Uninstall self mode (from Windows Apps & Features).
    if (hasFlag(args, L"--uninstall-self")) {
        uninstallSelf();
        CoUninitialize();
        return 0;
    }

    // 4. Background wait-and-apply mode (for staged LuzHook.dll updates when game exits).
    if (hasFlag(args, L"--wait-apply")) {
        const uint32_t pid = static_cast<uint32_t>(_wtoi(argValue(args, L"--pid").c_str()));
        const std::wstring stage = argValue(args, L"--pending");
        if (pid) {
            HANDLE proc = OpenProcess(SYNCHRONIZE, FALSE, pid);
            if (proc) {
                WaitForSingleObject(proc, INFINITE);
                CloseHandle(proc);
            }
            Sleep(500);  // wait for DLL unload
        }
        const EngineResult r = applyStagedPlan(stage.empty() ? pendingStageDir() : stage);
        CoUninitialize();
        return r.ok ? 0 : 1;
    }

    // 5. Headless CLI modes (--install-all, --install-default, --update-all, --status).
    if (hasFlag(args, L"--install-all") || hasFlag(args, L"--install-default") || hasFlag(args, L"--update-all") ||
        hasFlag(args, L"--status")) {
        const int rc = runHeadlessCli(args);
        CoUninitialize();
        return rc;
    }

    // 6. Interactive GUI mode.
    ui::LaunchOptions opts;
    opts.fromGame = hasFlag(args, L"--from-game");
    opts.autoUpdate = hasFlag(args, L"--auto-update");
    opts.noSelfInstall = hasFlag(args, L"--no-self-install");
    opts.gamePid = static_cast<uint32_t>(_wtoi(argValue(args, L"--pid").c_str()));
    opts.modsOverride = argValue(args, L"--mods");
    opts.catalogOverride = argValue(args, L"--catalog");

    // Support luz://update URI protocol.
    if (const std::wstring uri = argValue(args, L"--uri"); !uri.empty()) {
        if (uri.find(L"update") != std::wstring::npos) opts.autoUpdate = true;
    }

    ui::App app(std::move(opts));
    const int rc = app.run(inst, nCmdShow);
    CoUninitialize();
    return rc;
}
