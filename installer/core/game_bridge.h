// Live VODKA / LuzHook process coordination: hot-reload signaling, clean exit, focus restoration, and game launching.
#pragma once
#include <cstdint>
#include <string>

#include "core/catalog.h"
#include "detect.h"

namespace luz::inst {

struct LiveGame {
    bool running = false;
    uint32_t pid = 0;
    uint64_t hwnd = 0;
    bool hasSession = false;
    RuntimeSession session;
};

// Checks if VODKA/GTA VI is currently running (via hintPid, runtime-session.json, or vodka.exe process lookup).
LiveGame findLiveGame(const std::wstring& modsDir, uint32_t hintPid = 0);

// Triggers live plugin hot-reload in LuzHook via Local\LuzHook_Reload_<pid> event + fallback .reload-request marker.
bool triggerHotReload(const LiveGame& game, const std::wstring& modsDir);

// Brings the game window back into the foreground.
bool focusGameWindow(const LiveGame& game);

// Requests a clean shutdown via Local\LuzHook_CleanExit_<pid> + WM_CLOSE, waiting up to timeoutMs for process exit.
// Returns true if the process exited cleanly within timeoutMs.
bool requestCleanExitAndWait(const LiveGame& game, uint32_t timeoutMs = 15000);

// Relaunches VODKA using the exact captured commandLine/workingDir from RuntimeSession,
// falling back to launching vodka.exe with GameExe (or AmericasLauncher.exe).
bool relaunchGame(const LiveGame& previous, const DetectedSetup& setup, std::string* err = nullptr);

// Starts GTA VI via VODKA from the installer (when game is not running).
bool launchGame(const DetectedSetup& setup, std::string* err = nullptr);

}  // namespace luz::inst
