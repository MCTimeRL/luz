#include "deps.h"

#include <algorithm>
#include <map>

namespace luz::inst {
namespace {

bool isManagedModComponent(const CatalogComponent& c) {
    return c.installRoot != "installer";
}

void collectDepsDfs(const Catalog& cat, std::string_view id, bool pre, std::set<std::string>& visited,
                    std::vector<std::string>& ordered) {
    const CatalogComponent* cc = cat.find(id);
    if (!cc || !isManagedModComponent(*cc)) return;
    const ComponentRelease* rel = cc->latestRelease(pre);
    if (!rel) return;
    for (const auto& dep : rel->depends) {
        if (visited.insert(dep.id).second) {
            collectDepsDfs(cat, dep.id, pre, visited, ordered);
            ordered.push_back(dep.id);
        }
    }
}

}  // namespace

std::vector<std::string> dependenciesOf(const Catalog& cat, std::string_view id, bool includePrerelease) {
    std::set<std::string> visited;
    visited.insert(std::string(id));
    std::vector<std::string> ordered;
    collectDepsDfs(cat, id, includePrerelease, visited, ordered);
    return ordered;
}

std::vector<std::string> dependentsOf(const Catalog& cat, std::string_view id,
                                      const std::set<std::string>& activeSet, bool includePrerelease) {
    std::vector<std::string> result;
    for (const auto& candidate : activeSet) {
        if (candidate == id) continue;
        const auto deps = dependenciesOf(cat, candidate, includePrerelease);
        if (std::find(deps.begin(), deps.end(), id) != deps.end()) result.push_back(candidate);
    }
    return result;
}

void selectWithDependencies(const Catalog& cat, std::string_view id, std::set<std::string>& selection,
                            bool includePrerelease) {
    const CatalogComponent* cc = cat.find(id);
    if (!cc || !isManagedModComponent(*cc)) return;
    selection.insert(std::string(id));
    for (const auto& dep : dependenciesOf(cat, id, includePrerelease)) selection.insert(dep);
}

std::vector<std::string> deselectWithDependents(const Catalog& cat, std::string_view id,
                                                std::set<std::string>& selection, bool includePrerelease) {
    std::vector<std::string> removedDependents = dependentsOf(cat, id, selection, includePrerelease);
    selection.erase(std::string(id));
    for (const auto& d : removedDependents) selection.erase(d);
    return removedDependents;
}

std::set<std::string> defaultSelection(const Catalog& cat, const InstalledState& installed, bool includePrerelease) {
    std::set<std::string> sel;
    if (!installed.components.empty()) {
        for (const auto& ic : installed.components) {
            if (cat.find(ic.id)) selectWithDependencies(cat, ic.id, sel, includePrerelease);
        }
        return sel;
    }
    for (const auto& cc : cat.components) {
        if (!isManagedModComponent(cc)) continue;
        if (cc.required || cc.defaultSelected) selectWithDependencies(cat, cc.id, sel, includePrerelease);
    }
    return sel;
}

InstallPlan buildPlan(const Catalog& cat, const InstalledState& installed, const std::set<std::string>& desired,
                      bool includePrerelease, bool onlyUpdates) {
    InstallPlan plan;

    // 1. Expand desired set with all transitive dependencies (strict enforcement).
    std::set<std::string> target = desired;
    std::set<std::string> pulled;
    for (const auto& id : desired) {
        for (const auto& dep : dependenciesOf(cat, id, includePrerelease)) {
            if (target.insert(dep).second) pulled.insert(dep);
        }
    }

    // 2. Determine which components need Install or Update.
    std::map<std::string, PlanStep> pendingUp;
    for (const auto& id : target) {
        const CatalogComponent* cc = cat.find(id);
        if (!cc || !isManagedModComponent(*cc)) continue;
        const ComponentRelease* rel = cc->latestRelease(includePrerelease);
        if (!rel) {
            plan.error = "No release found for " + cc->name + " in selected channel";
            return plan;
        }
        const InstalledComponent* inst = installed.find(id);
        if (!inst) {
            if (onlyUpdates) continue;
            PlanStep st;
            st.action = PlanAction::Install;
            st.id = cc->id;
            st.name = cc->name;
            st.toVersion = rel->version;
            st.pulledByDependency = pulled.count(cc->id) > 0;
            st.restartRequired = cc->restartRequired;
            st.component = cc;
            st.release = rel;
            pendingUp[cc->id] = std::move(st);
        } else if (isNewerVersion(rel->version, inst->version)) {
            PlanStep st;
            st.action = PlanAction::Update;
            st.id = cc->id;
            st.name = cc->name;
            st.fromVersion = inst->version;
            st.toVersion = rel->version;
            st.pulledByDependency = pulled.count(cc->id) > 0;
            st.restartRequired = cc->restartRequired;
            st.component = cc;
            st.release = rel;
            pendingUp[cc->id] = std::move(st);
        }
    }

    // 3. Enforce minVersion constraints: if any step in pendingUp depends on dep with minVersion > installed, pull dep update.
    bool changed = true;
    while (changed) {
        changed = false;
        std::vector<std::string> keys;
        for (const auto& [k, _] : pendingUp) keys.push_back(k);
        for (const auto& k : keys) {
            const PlanStep& st = pendingUp[k];
            if (!st.release) continue;
            for (const auto& dep : st.release->depends) {
                if (pendingUp.count(dep.id)) continue;
                const InstalledComponent* depInst = installed.find(dep.id);
                const bool needsDep = !depInst || !satisfiesMinVersion(depInst->version, dep.minVersion);
                if (!needsDep) continue;
                const CatalogComponent* depCat = cat.find(dep.id);
                const ComponentRelease* depRel = depCat ? depCat->latestRelease(includePrerelease) : nullptr;
                if (!depCat || !depRel) {
                    plan.error = "Missing required dependency " + dep.id + " for " + st.name;
                    return plan;
                }
                if (!satisfiesMinVersion(depRel->version, dep.minVersion)) {
                    plan.error = st.name + " requires " + depCat->name + " >= " + dep.minVersion +
                                 " (latest available: " + depRel->version + ")";
                    return plan;
                }
                PlanStep ds;
                ds.action = depInst ? PlanAction::Update : PlanAction::Install;
                ds.id = depCat->id;
                ds.name = depCat->name;
                ds.fromVersion = depInst ? depInst->version : "";
                ds.toVersion = depRel->version;
                ds.pulledByDependency = true;
                ds.restartRequired = depCat->restartRequired;
                ds.component = depCat;
                ds.release = depRel;
                pendingUp[depCat->id] = std::move(ds);
                changed = true;
            }
        }
    }

    // 4. Topological order for Install/Update: dependencies first!
    std::set<std::string> emitted;
    auto emitUp = [&](auto& self, const std::string& id) -> void {
        if (!pendingUp.count(id) || !emitted.insert(id).second) return;
        const PlanStep& st = pendingUp[id];
        if (st.release) {
            for (const auto& dep : st.release->depends) self(self, dep.id);
        }
        plan.totalDownloadBytes += st.release ? st.release->size : 0;
        plan.requiresRestart |= st.restartRequired;
        plan.steps.push_back(st);
    };
    // Deterministic ordering: required components first, then catalog order.
    for (const auto& cc : cat.components)
        if (pendingUp.count(cc.id)) emitUp(emitUp, cc.id);

    // 5. Uninstalls (only when !onlyUpdates): dependents removed BEFORE base dependencies!
    if (!onlyUpdates) {
        std::vector<PlanStep> removals;
        for (const auto& inst : installed.components) {
            if (target.count(inst.id)) continue;
            const CatalogComponent* cc = cat.find(inst.id);
            PlanStep st;
            st.action = PlanAction::Uninstall;
            st.id = inst.id;
            st.name = cc ? cc->name : inst.id;
            st.fromVersion = inst.version;
            st.restartRequired = cc ? cc->restartRequired : (inst.id == "luzhook");
            st.component = cc;
            removals.push_back(std::move(st));
        }
        // Sort removals so non-required plugins are removed before LuzHook.
        std::stable_sort(removals.begin(), removals.end(), [](const PlanStep& a, const PlanStep& b) {
            const bool aBase = a.id == "luzhook" || (a.component && a.component->required);
            const bool bBase = b.id == "luzhook" || (b.component && b.component->required);
            return aBase < bBase;
        });
        for (auto& st : removals) {
            plan.requiresRestart |= st.restartRequired;
            plan.steps.push_back(std::move(st));
        }
    }

    if (!plan.steps.empty() && !plan.requiresRestart) {
        plan.canHotReload = true;
    }
    return plan;
}

}  // namespace luz::inst
