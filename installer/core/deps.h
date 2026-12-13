// Strict dependency graph resolver for Luz components.
#pragma once
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "core/catalog.h"

namespace luz::inst {

enum class PlanAction { Install, Update, Uninstall };

struct PlanStep {
    PlanAction action = PlanAction::Install;
    std::string id;
    std::string name;
    std::string fromVersion;
    std::string toVersion;
    bool pulledByDependency = false;
    bool restartRequired = false;
    const CatalogComponent* component = nullptr;
    const ComponentRelease* release = nullptr;
};

struct InstallPlan {
    std::vector<PlanStep> steps;
    bool requiresRestart = false;  // true if any step touches LuzHook.dll while game runs
    bool canHotReload = false;     // true if any plugin (.asi) changes without requiring restart
    uint64_t totalDownloadBytes = 0;
    std::string error;
};

// Returns all transitive dependencies (IDs) required by component ID in the catalog.
std::vector<std::string> dependenciesOf(const Catalog& cat, std::string_view id, bool includePrerelease);

// Returns all components in `activeSet` (currently selected or installed) that depend on `id`.
std::vector<std::string> dependentsOf(const Catalog& cat, std::string_view id,
                                      const std::set<std::string>& activeSet, bool includePrerelease);

// Adds `id` plus all required transitive dependencies into `selection`.
void selectWithDependencies(const Catalog& cat, std::string_view id, std::set<std::string>& selection,
                            bool includePrerelease);

// Removes `id` plus all components in `selection` that transitively depend on `id`.
// Returns the list of additionally removed dependent IDs.
std::vector<std::string> deselectWithDependents(const Catalog& cat, std::string_view id,
                                                std::set<std::string>& selection, bool includePrerelease);

// Builds default first-time selection (all components with defaultSelected=true, plus their dependencies).
std::set<std::string> defaultSelection(const Catalog& cat, const InstalledState& installed, bool includePrerelease);

// Builds an ordered install/update/uninstall plan from desired selected IDs vs installed state:
//   - Dependencies always installed/updated BEFORE dependents (e.g. LuzHook before Luz/LuzMenu/LuzLink).
//   - If a selected component is installed but outdated, it becomes an Update step.
//   - If an installed component's update requires a newer dependency (minVersion), that dependency is automatically upgraded.
//   - Any installed component NOT in `desired` becomes an Uninstall step (dependents removed before base).
InstallPlan buildPlan(const Catalog& cat, const InstalledState& installed, const std::set<std::string>& desired,
                      bool includePrerelease, bool onlyUpdates = false);

}  // namespace luz::inst
