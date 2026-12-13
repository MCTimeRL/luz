// Runner, game folder and mods folder auto-detection (VODKA first; modularly extensible for future runners).
#pragma once
#include <string>
#include <vector>

namespace luz::inst {

enum class RunnerKind { Vodka };

struct DetectedSetup {
    RunnerKind runner = RunnerKind::Vodka;
    std::wstring vodkaExe;           // full path to vodka.exe
    std::wstring runnerDir;          // folder containing vodka.exe
    std::wstring gameDir;            // GTA VI game folder (contains game_scarlett_master.exe)
    std::wstring gameExe;            // full path to game_scarlett_master.exe
    std::wstring modsDir;            // target mods folder (<runnerDir>\mods or LARP_MODS_DIR)
    std::wstring americasLauncherExe; // optional path to AmericasLauncher.exe
    std::string detectedFrom;        // "running-process", "americas-launcher", "env", "saved", "scan", "manual"
    bool vodkaFound = false;
    bool gameFound = false;
    bool modsExists = false;         // false => will be created automatically on install
};

struct InstallerConfig {
    std::wstring vodkaExe;
    std::wstring gameDir;
    std::wstring modsDir;
    std::string language = "auto";  // "auto", "de", "en"
    bool includePrerelease = true;
    bool desktopShortcut = false;
};

// Runs the VODKA detection pipeline:
//   1. Running vodka.exe process (and mods\Luz\settings\runtime-session.json)
//   2. AmericasLauncher (%LOCALAPPDATA%\AmericasLauncher\config.json & sources\vodka)
//   3. Environment variables (LARP_MODS_DIR, LUZ_MODS)
//   4. Saved installer config (if valid)
//   5. Fast targeted scan of common game folders (C:\Games, D:\Games, E:\Games, %LOCALAPPDATA%\vodka, Desktop)
DetectedSetup detectVodkaSetup(const InstallerConfig* saved = nullptr, const std::wstring& overrideModsDir = {});

// Re-derives runnerDir, gameExe, modsDir, and found flags after the user edits any path manually.
void refreshSetupStatus(DetectedSetup& setup);

// Parses an AmericasLauncher config.json file (exposed for unit testing).
bool parseAmericasLauncherConfig(const std::wstring& configPath, const std::wstring& localAppData,
                                 DetectedSetup& out);

// Load / save %LOCALAPPDATA%\Luz\installer.json.
std::wstring installerConfigPath();
bool loadInstallerConfig(InstallerConfig& out, const std::wstring& path = {});
bool saveInstallerConfig(const InstallerConfig& cfg, const std::wstring& path = {});

}  // namespace luz::inst
