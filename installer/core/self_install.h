// Self-installation (%LOCALAPPDATA%\Luz\LuzInstaller.exe), shortcuts, Windows Apps & Features registration,
// luz:// URI protocol, self-update, and clean self-uninstall.
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

#include "download.h"

namespace luz::inst {

inline constexpr const char* kInstallerVersion = "1.0.0-rc.2";

std::wstring selfInstallDir();
std::wstring selfInstalledExePath();
std::wstring pendingStageDir();
std::wstring currentExePath();
bool isRunningFromInstalledLocation();

// Installs the currently running EXE into %LOCALAPPDATA%\Luz\LuzInstaller.exe, registers HKCU\Software\Luz,
// Apps & Features uninstall entry, luz:// URI protocol, Start Menu shortcut, and optional Desktop shortcut.
bool ensureSelfInstalled(bool createDesktopShortcut, std::string* err = nullptr);

// Updates HKCU\Software\Luz cached setup paths so in-game Luz and external callers stay in sync.
void saveRegistrySetupPaths(const std::wstring& modsDir, const std::wstring& gameDir, const std::wstring& vodkaExe);

// Downloads new LuzInstaller.exe, verifies SHA-256, and launches it with `--finish-self-update`.
// Returns true if the replacement process started cleanly (caller should exit immediately).
bool startSelfUpdate(const std::wstring& downloadUrl, const std::string& expectedSha256, const ProgressFn& onProgress,
                     const std::atomic<bool>* cancel, std::string* err);

// Called by `--finish-self-update --target <oldExe> --pid <oldPid>`: waits for old process, overwrites target,
// relaunches target, and returns true.
bool finishSelfUpdate(const std::wstring& targetPath, uint32_t oldPid);

// Spawns an invisible background waiter (`LuzInstaller.exe --wait-apply --pid <pid> --pending <dir>`)
// that applies a staged LuzHook update immediately when vodka.exe exits.
bool spawnPendingWaiter(uint32_t pid, const std::wstring& stageDir);

// Called by `--uninstall-self`: removes shortcuts, registry entries, and schedules EXE self-deletion.
bool uninstallSelf();

}  // namespace luz::inst
