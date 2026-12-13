// Transactional install, update, uninstall, legacy conflict migration, and pending-on-exit staging engine.
#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <vector>

#include "core/catalog.h"
#include "deps.h"
#include "detect.h"

namespace luz::inst {

struct EngineProgress {
    float fraction = 0.0f;  // 0..1 overall progress
    std::string stage;      // "download", "verify", "migrate", "extract", "uninstall", "done"
    std::string component;
    std::string detail;
};

using EngineProgressFn = std::function<void(const EngineProgress&)>;

struct EngineResult {
    bool ok = false;
    std::string error;
    std::vector<std::string> movedLegacyFiles;  // moved into _before-luzhook-<time>
    std::wstring backupFolder;
    bool touchedPlugins = false;
    bool touchedHook = false;
};

// Executes PLAN into `setup.modsDir` (auto-creating mods\ and mods\Luz\settings\ if needed).
// Downloads and verifies SHA-256 of ALL planned packages BEFORE modifying mods\.
// Preserves mods\Luz\settings\, crash\, saves\ on install/update (and on uninstall unless deleteSettings=true).
EngineResult executePlan(const DetectedSetup& setup, const InstallPlan& plan, InstalledState& inOutInstalled,
                         bool deleteSettings, const EngineProgressFn& onProgress, const std::atomic<bool>* cancel);

// Downloads & verifies all Install/Update steps into `stageDir` (%LOCALAPPDATA%\Luz\pending) and writes pending.json
// so `--wait-apply --pid <pid>` can apply the update cleanly the moment vodka.exe exits.
bool stagePendingPlan(const std::wstring& stageDir, const DetectedSetup& setup, const InstallPlan& plan,
                      const EngineProgressFn& onProgress, const std::atomic<bool>* cancel, std::string* err);

// Applies a previously staged pending plan from `stageDir` and deletes `stageDir` on success.
EngineResult applyStagedPlan(const std::wstring& stageDir);

// Migrates incompatible ViceHook / legacy Luz files out of modsDir into mods\_before-luzhook-<time>\.
// Preserves settings into mods\Luz\settings\.
std::wstring migrateLegacyConflicts(const std::wstring& modsDir, std::vector<std::string>& movedOut);

}  // namespace luz::inst
