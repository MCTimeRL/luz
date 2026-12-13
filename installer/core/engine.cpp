#include "engine.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>

#include "core/json.h"
#include "download.h"

namespace luz::inst {
namespace {

namespace fs = std::filesystem;

std::wstring nowFolderStamp() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[32]{};
    swprintf_s(buf, L"%04u%02u%02u-%02u%02u%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

bool existsAny(const std::wstring& p) {
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::string readFileUtf8Local(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 4 * 1024 * 1024) {
        CloseHandle(h);
        return {};
    }
    std::string out(static_cast<size_t>(sz.QuadPart), '\0');
    DWORD got = 0;
    BOOL ok = ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr);
    CloseHandle(h);
    if (!ok) return {};
    out.resize(got);
    return out;
}

bool writeFileUtf8Local(const std::wstring& path, const std::string& content) {
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    BOOL ok = WriteFile(h, content.data(), static_cast<DWORD>(content.size()), &wrote, nullptr) && wrote == content.size();
    CloseHandle(h);
    return ok != FALSE;
}

std::vector<std::wstring> defaultPreservePrefixes() {
    return {L"Luz\\settings\\", L"Luz\\crash\\", L"Luz\\saves\\"};
}

bool isZipFile(const std::wstring& p) {
    if (p.size() < 4) return false;
    return _wcsicmp(p.c_str() + p.size() - 4, L".zip") == 0;
}

}  // namespace

std::wstring migrateLegacyConflicts(const std::wstring& modsDir, std::vector<std::string>& movedOut) {
    movedOut.clear();
    if (modsDir.empty()) return {};

    const std::wstring home = modsDir + L"\\Luz";
    const std::wstring settings = home + L"\\settings";
    std::error_code ec;
    fs::create_directories(settings, ec);

    // Carry over old settings before moving legacy files aside.
    for (const wchar_t* f : {L"Luz.ini", L"profiles.txt"}) {
        const std::wstring oldP = home + L"\\" + f;
        const std::wstring newP = settings + L"\\" + f;
        if (existsAny(oldP) && !existsAny(newP)) MoveFileExW(oldP.c_str(), newP.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    const std::wstring oldMenuIni = modsDir + L"\\LuzMenu\\LuzMenu.ini";
    const std::wstring newMenuIni = settings + L"\\LuzMenu.ini";
    if (existsAny(oldMenuIni) && !existsAny(newMenuIni)) CopyFileW(oldMenuIni.c_str(), newMenuIni.c_str(), TRUE);

    // Clear stale pre-layout session if present at old location.
    const std::wstring oldSess = home + L"\\session.txt";
    if (existsAny(oldSess)) {
        DeleteFileW(oldSess.c_str());
        const std::wstring newSess = settings + L"\\session.txt";
        if (!existsAny(newSess)) writeFileUtf8Local(newSess, "pid=0\r\nrunning=0");
    }

    const wchar_t* conflicts[] = {
        L"ViceHook.dll",   L"ViceHook.log",     L"ViceMenu.asi",    L"ViceMenu.asi.off", L"ViceMenu.ini",
        L"ViceMenu.luz.json", L"ViceConsole.log", L"ViceTrace.log", L"Luz.asi",          L"LuzMenu.asi",
        L"LuzMenu.asi.off", L"LuzMenu.luz.json", L"worldsmith.luz.json", L"LuzMenu",
    };

    std::wstring backupDir;
    for (const wchar_t* name : conflicts) {
        const std::wstring src = modsDir + L"\\" + name;
        if (!existsAny(src)) continue;
        if (backupDir.empty()) {
            backupDir = modsDir + L"\\_before-luzhook-" + nowFolderStamp();
            fs::create_directories(backupDir, ec);
        }
        const std::wstring dst = backupDir + L"\\" + name;
        if (MoveFileExW(src.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
            movedOut.push_back(wideToUtf8(name));
        }
    }
    return backupDir;
}

EngineResult executePlan(const DetectedSetup& setup, const InstallPlan& plan, InstalledState& inOutInstalled,
                         bool deleteSettings, const EngineProgressFn& onProgress, const std::atomic<bool>* cancel) {
    EngineResult res;
    if (setup.modsDir.empty()) {
        res.error = "No VODKA mods folder configured";
        return res;
    }
    if (!plan.error.empty()) {
        res.error = plan.error;
        return res;
    }
    if (plan.steps.empty()) {
        res.ok = true;
        return res;
    }

    auto report = [&](float frac, const char* stage, const std::string& comp, const std::string& detail) {
        if (onProgress) onProgress({frac, stage, comp, detail});
    };

    // Ensure mods\ and mods\Luz\settings\ exist.
    std::error_code ec;
    fs::create_directories(fs::path(setup.modsDir) / L"Luz" / L"settings", ec);
    if (ec) {
        res.error = "Could not create mods folder: " + ec.message();
        return res;
    }

    // Prepare temp download folder.
    wchar_t tempBase[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tempBase);
    const std::wstring tempDir =
        std::wstring(tempBase) + L"LuzInstaller-" + std::to_wstring(GetCurrentProcessId()) + L"-" + nowFolderStamp();
    fs::create_directories(tempDir, ec);

    // Phase 1: Download & SHA-256 verify all Install/Update steps BEFORE mutating mods\.
    struct Downloaded {
        size_t stepIndex = 0;
        std::wstring localPath;
        std::string sha256;
    };
    std::vector<Downloaded> downloads;
    size_t dlTotalCount = 0;
    for (const auto& s : plan.steps)
        if (s.action != PlanAction::Uninstall) ++dlTotalCount;

    size_t dlDone = 0;
    for (size_t i = 0; i < plan.steps.size(); ++i) {
        const auto& st = plan.steps[i];
        if (st.action == PlanAction::Uninstall) continue;
        if (!st.release || st.release->downloadUrl.empty()) {
            res.error = "Missing download URL for " + st.name;
            fs::remove_all(tempDir, ec);
            return res;
        }
        const std::wstring url = utf8ToWide(st.release->downloadUrl);
        std::wstring ext = L".zip";
        if (url.size() >= 4 && _wcsicmp(url.c_str() + url.size() - 4, L".asi") == 0) ext = L".asi";
        else if (url.size() >= 4 && _wcsicmp(url.c_str() + url.size() - 4, L".dll") == 0) ext = L".dll";
        const std::wstring localFile = tempDir + L"\\" + utf8ToWide(st.id) + ext;

        const float baseFrac = dlTotalCount ? (0.60f * static_cast<float>(dlDone) / static_cast<float>(dlTotalCount)) : 0.f;
        const float spanFrac = dlTotalCount ? (0.60f / static_cast<float>(dlTotalCount)) : 0.60f;
        report(baseFrac, "download", st.name, st.toVersion);

        std::string err;
        const bool ok = downloadFile(
            url, localFile,
            [&](uint64_t got, uint64_t total) {
                float sub = total > 0 ? static_cast<float>(got) / static_cast<float>(total) : 0.5f;
                sub = std::clamp(sub, 0.f, 1.f);
                report(baseFrac + spanFrac * sub, "download", st.name, st.toVersion);
            },
            cancel, &err);
        if (!ok) {
            res.error = "Download failed (" + st.name + "): " + err;
            fs::remove_all(tempDir, ec);
            return res;
        }

        report(baseFrac + spanFrac, "verify", st.name, "SHA-256");
        std::string actualSha;
        if (!sha256File(localFile, actualSha, &err)) {
            res.error = "SHA-256 error (" + st.name + "): " + err;
            fs::remove_all(tempDir, ec);
            return res;
        }
        if (!st.release->sha256.empty() && actualSha != st.release->sha256) {
            res.error = "SHA-256 mismatch for " + st.name + " (expected " + st.release->sha256.substr(0, 12) +
                        "..., got " + actualSha.substr(0, 12) + "...)";
            fs::remove_all(tempDir, ec);
            return res;
        }
        downloads.push_back({i, localFile, actualSha});
        ++dlDone;
    }

    // Phase 2: Migrate conflicting legacy files (ViceHook, old layout) before installing.
    if (!downloads.empty()) {
        report(0.65f, "migrate", "LuzHook", "");
        res.backupFolder = migrateLegacyConflicts(setup.modsDir, res.movedLegacyFiles);
    }

    // Phase 3: Apply installs / updates.
    const auto preserve = defaultPreservePrefixes();
    size_t applied = 0;
    const size_t totalApply = plan.steps.size();
    for (const auto& d : downloads) {
        const auto& st = plan.steps[d.stepIndex];
        const float frac = 0.68f + 0.28f * static_cast<float>(applied) / static_cast<float>(std::max<size_t>(1, totalApply));
        report(frac, "extract", st.name, st.toVersion);

        std::vector<std::string> files;
        std::string err;
        if (isZipFile(d.localPath)) {
            if (!extractZipToDir(d.localPath, setup.modsDir, true, preserve, files, &err)) {
                res.error = "Install failed (" + st.name + "): " + err;
                fs::remove_all(tempDir, ec);
                return res;
            }
        } else {
            // Direct single-file asset fallback (e.g. Luz.asi / LuzMenu.asi).
            std::wstring rel = (st.component && st.component->installRoot == "mods")
                                   ? utf8ToWide(st.component->primaryFile)
                                   : (L"Luz\\" + utf8ToWide(st.component ? st.component->primaryFile : (st.id + ".asi")));
            const std::wstring target = setup.modsDir + L"\\" + rel;
            fs::create_directories(fs::path(target).parent_path(), ec);
            if (!CopyFileW(d.localPath.c_str(), target.c_str(), FALSE)) {
                res.error = "Could not copy " + st.name + " into mods folder";
                fs::remove_all(tempDir, ec);
                return res;
            }
            files.push_back(wideToUtf8(rel));
        }

        // Remove stale .off counterpart if updating/reinstalling a previously disabled plugin.
        if (st.component && !st.component->primaryFile.empty()) {
            const std::wstring prefix = st.component->installRoot == "mods" ? L"" : L"Luz\\";
            const std::wstring offFile = setup.modsDir + L"\\" + prefix + utf8ToWide(st.component->primaryFile) + L".off";
            if (existsAny(offFile)) DeleteFileW(offFile.c_str());
        }

        InstalledComponent* ic = inOutInstalled.findMut(st.id);
        if (!ic) {
            inOutInstalled.components.push_back({});
            ic = &inOutInstalled.components.back();
            ic->id = st.id;
        }
        ic->version = st.toVersion;
        ic->sha256 = d.sha256;
        ic->installedAt = utcNowIso();
        ic->files = std::move(files);
        ic->managed = true;

        if (st.restartRequired) res.touchedHook = true;
        else res.touchedPlugins = true;
        ++applied;
    }

    // Phase 4: Uninstall steps.
    for (const auto& st : plan.steps) {
        if (st.action != PlanAction::Uninstall) continue;
        const float frac = 0.68f + 0.28f * static_cast<float>(applied) / static_cast<float>(std::max<size_t>(1, totalApply));
        report(frac, "uninstall", st.name, st.fromVersion);

        if (const InstalledComponent* ic = inOutInstalled.find(st.id)) {
            for (const auto& rel : ic->files) {
                const std::wstring full = setup.modsDir + L"\\" + utf8ToWide(rel);
                if (existsAny(full) && !DeleteFileW(full.c_str())) {
                    res.error = "Could not remove " + rel + " (is GTA VI / VODKA running?)";
                    fs::remove_all(tempDir, ec);
                    return res;
                }
                const std::wstring off = full + L".off";
                if (existsAny(off)) DeleteFileW(off.c_str());
            }
        } else if (st.component && !st.component->primaryFile.empty()) {
            const std::wstring prefix = st.component->installRoot == "mods" ? L"" : L"Luz\\";
            const std::wstring full = setup.modsDir + L"\\" + prefix + utf8ToWide(st.component->primaryFile);
            if (existsAny(full)) DeleteFileW(full.c_str());
            if (existsAny(full + L".off")) DeleteFileW((full + L".off").c_str());
            if (!st.component->manifestFile.empty()) {
                const std::wstring mf = setup.modsDir + L"\\Luz\\" + utf8ToWide(st.component->manifestFile);
                if (existsAny(mf)) DeleteFileW(mf.c_str());
            }
        }

        inOutInstalled.components.erase(
            std::remove_if(inOutInstalled.components.begin(), inOutInstalled.components.end(),
                           [&](const InstalledComponent& c) { return c.id == st.id; }),
            inOutInstalled.components.end());

        if (st.restartRequired) res.touchedHook = true;
        else res.touchedPlugins = true;
        ++applied;
    }

    if (deleteSettings && inOutInstalled.components.empty()) {
        fs::remove_all(fs::path(setup.modsDir) / L"Luz" / L"settings", ec);
    } else {
        inOutInstalled.runner = "vodka";
        inOutInstalled.modsDir = wideToUtf8(setup.modsDir);
        inOutInstalled.gameDir = wideToUtf8(setup.gameDir);
        inOutInstalled.vodkaExe = wideToUtf8(setup.vodkaExe);
        saveInstalledState(setup.modsDir, inOutInstalled);
    }

    fs::remove_all(tempDir, ec);
    report(1.0f, "done", "", "");
    res.ok = true;
    return res;
}

bool stagePendingPlan(const std::wstring& stageDir, const DetectedSetup& setup, const InstallPlan& plan,
                      const EngineProgressFn& onProgress, const std::atomic<bool>* cancel, std::string* err) {
    std::error_code ec;
    fs::remove_all(stageDir, ec);
    fs::create_directories(stageDir, ec);

    std::string manifest = "{\n";
    manifest += "  \"modsDir\": " + jsonQuote(wideToUtf8(setup.modsDir)) + ",\n";
    manifest += "  \"gameDir\": " + jsonQuote(wideToUtf8(setup.gameDir)) + ",\n";
    manifest += "  \"vodkaExe\": " + jsonQuote(wideToUtf8(setup.vodkaExe)) + ",\n";
    manifest += "  \"items\": [\n";

    size_t idx = 0;
    size_t count = 0;
    for (const auto& s : plan.steps)
        if (s.action != PlanAction::Uninstall) ++count;

    bool first = true;
    for (const auto& st : plan.steps) {
        if (st.action == PlanAction::Uninstall || !st.release) continue;
        const std::wstring file = stageDir + L"\\" + utf8ToWide(st.id) + L".zip";
        const float base = count ? (static_cast<float>(idx) / static_cast<float>(count)) : 0.f;
        const float span = count ? (1.0f / static_cast<float>(count)) : 1.f;
        if (onProgress) onProgress({base, "download", st.name, st.toVersion});

        std::string derr;
        if (!downloadFile(
                utf8ToWide(st.release->downloadUrl), file,
                [&](uint64_t got, uint64_t tot) {
                    float f = tot > 0 ? static_cast<float>(got) / static_cast<float>(tot) : 0.5f;
                    if (onProgress) onProgress({base + span * std::clamp(f, 0.f, 1.f), "download", st.name, st.toVersion});
                },
                cancel, &derr)) {
            if (err) *err = derr;
            return false;
        }
        std::string actualSha;
        if (!sha256File(file, actualSha, &derr)) {
            if (err) *err = derr;
            return false;
        }
        if (!st.release->sha256.empty() && actualSha != st.release->sha256) {
            if (err) *err = "SHA-256 mismatch for " + st.name;
            return false;
        }
        if (!first) manifest += ",\n";
        first = false;
        manifest += "    {\"id\": " + jsonQuote(st.id) + ", \"version\": " + jsonQuote(st.toVersion) +
                    ", \"sha256\": " + jsonQuote(actualSha) + ", \"file\": " + jsonQuote(st.id + ".zip") +
                    ", \"restartRequired\": " + std::string(st.restartRequired ? "true" : "false") + "}";
        ++idx;
    }
    manifest += "\n  ]\n}\n";
    if (!writeFileUtf8Local(stageDir + L"\\pending.json", manifest)) {
        if (err) *err = "could not write pending.json";
        return false;
    }
    if (onProgress) onProgress({1.0f, "done", "", ""});
    return true;
}

EngineResult applyStagedPlan(const std::wstring& stageDir) {
    EngineResult res;
    const std::string text = readFileUtf8Local(stageDir + L"\\pending.json");
    Json root;
    if (text.empty() || !parseJson(text, root, nullptr) || root.type != Json::Type::Object) {
        res.error = "missing or corrupt pending.json";
        return res;
    }
    DetectedSetup setup;
    setup.modsDir = utf8ToWide(root.str("modsDir"));
    setup.gameDir = utf8ToWide(root.str("gameDir"));
    setup.vodkaExe = utf8ToWide(root.str("vodkaExe"));
    if (setup.modsDir.empty()) {
        res.error = "pending.json missing modsDir";
        return res;
    }

    auto installed = loadInstalledState(setup.modsDir);
    const auto preserve = defaultPreservePrefixes();
    if (const Json* items = root.get("items"); items && items->type == Json::Type::Array) {
        for (const Json& it : items->array) {
            if (it.type != Json::Type::Object) continue;
            const std::string id = it.str("id");
            const std::string ver = it.str("version");
            const std::string sha = it.str("sha256");
            const std::wstring zipFile = stageDir + L"\\" + utf8ToWide(it.str("file"));
            std::vector<std::string> files;
            std::string err;
            if (!extractZipToDir(zipFile, setup.modsDir, true, preserve, files, &err)) {
                res.error = err;
                return res;
            }
            InstalledComponent* ic = installed.findMut(id);
            if (!ic) {
                installed.components.push_back({});
                ic = &installed.components.back();
                ic->id = id;
            }
            ic->version = ver;
            ic->sha256 = sha;
            ic->installedAt = utcNowIso();
            ic->files = std::move(files);
            ic->managed = true;
            const Json* rr = it.get("restartRequired");
            if (rr && rr->type == Json::Type::Bool && rr->boolean) res.touchedHook = true;
            else res.touchedPlugins = true;
        }
    }

    installed.modsDir = wideToUtf8(setup.modsDir);
    installed.gameDir = wideToUtf8(setup.gameDir);
    installed.vodkaExe = wideToUtf8(setup.vodkaExe);
    saveInstalledState(setup.modsDir, installed);

    std::error_code ec;
    fs::remove_all(stageDir, ec);
    res.ok = true;
    return res;
}

}  // namespace luz::inst
