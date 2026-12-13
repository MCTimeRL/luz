#include "detect.h"

#include <windows.h>
#include <tlhelp32.h>

#include <filesystem>

#include "core/catalog.h"
#include "core/json.h"

namespace luz::inst {
namespace {

namespace fs = std::filesystem;

std::wstring envW(const wchar_t* name) {
    wchar_t buf[1024]{};
    DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    return (n > 0 && n < std::size(buf)) ? std::wstring(buf, n) : std::wstring();
}

bool isFile(const std::wstring& p) {
    if (p.empty()) return false;
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool isDir(const std::wstring& p) {
    if (p.empty()) return false;
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

std::wstring parentOf(const std::wstring& p) {
    if (p.empty()) return {};
    size_t cut = p.find_last_of(L"\\/");
    return cut == std::wstring::npos ? std::wstring() : p.substr(0, cut);
}

std::string readTextFile(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 2 * 1024 * 1024) {
        CloseHandle(h);
        return {};
    }
    std::string data(static_cast<size_t>(sz.QuadPart), '\0');
    DWORD got = 0;
    BOOL ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &got, nullptr);
    CloseHandle(h);
    if (!ok) return {};
    data.resize(got);
    return data;
}

bool writeTextFile(const std::wstring& path, const std::string& content) {
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    const std::wstring tmp = path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    const BOOL ok = WriteFile(h, content.data(), static_cast<DWORD>(content.size()), &wrote, nullptr) &&
                    wrote == content.size();
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

std::wstring findRunningVodkaExe() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return {};
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    std::wstring result;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"vodka.exe") == 0) {
                HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
                if (proc) {
                    wchar_t path[MAX_PATH * 2]{};
                    DWORD len = static_cast<DWORD>(std::size(path));
                    if (QueryFullProcessImageNameW(proc, 0, path, &len) && len > 0) result.assign(path, len);
                    CloseHandle(proc);
                }
                if (!result.empty()) break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return result;
}

std::wstring resolveVodkaExeInRoot(const std::wstring& root) {
    if (root.empty()) return {};
    if (isFile(root)) return root;
    const std::wstring candidates[] = {
        root + L"\\vodka.exe",
        root + L"\\target\\release\\vodka.exe",
        root + L"\\bin\\vodka.exe",
    };
    for (const auto& c : candidates)
        if (isFile(c)) return c;
    return {};
}

std::wstring probeGameExeInFolder(const std::wstring& dir) {
    if (dir.empty()) return {};
    if (isFile(dir + L"\\game_scarlett_master.exe")) return dir + L"\\game_scarlett_master.exe";
    if (isFile(dir + L"\\game\\game_scarlett_master.exe")) return dir + L"\\game\\game_scarlett_master.exe";
    return {};
}

}  // namespace

bool parseAmericasLauncherConfig(const std::wstring& configPath, const std::wstring& localAppData,
                                 DetectedSetup& out) {
    const std::string body = readTextFile(configPath);
    if (body.empty()) return false;
    Json j;
    if (!parseJson(body, j, nullptr) || j.type != Json::Type::Object) return false;

    bool foundAny = false;
    const std::wstring gameExe = utf8ToWide(j.str("GameExe"));
    const std::wstring gameFolder = utf8ToWide(j.str("GameFolder"));
    if (!gameExe.empty() && isFile(gameExe)) {
        out.gameExe = gameExe;
        out.gameDir = parentOf(gameExe);
        foundAny = true;
    } else if (!gameFolder.empty()) {
        const std::wstring probed = probeGameExeInFolder(gameFolder);
        if (!probed.empty()) {
            out.gameExe = probed;
            out.gameDir = parentOf(probed);
            foundAny = true;
        } else if (isDir(gameFolder)) {
            out.gameDir = gameFolder;
            foundAny = true;
        }
    }

    // Check AmericasLauncher.exe beside game folder's parent.
    if (!out.gameDir.empty()) {
        const std::wstring al = parentOf(out.gameDir) + L"\\AmericasLauncher.exe";
        if (isFile(al)) out.americasLauncherExe = al;
    }

    // VODKA executable: VodkaRoot -> CustomRunnersDir -> default AmericasLauncher\sources\vodka
    std::vector<std::wstring> vodkaRoots;
    const std::wstring vodkaRoot = utf8ToWide(j.str("VodkaRoot"));
    if (!vodkaRoot.empty()) vodkaRoots.push_back(vodkaRoot);
    const std::wstring customDir = utf8ToWide(j.str("CustomRunnersDir"));
    if (!customDir.empty()) vodkaRoots.push_back(customDir + L"\\vodka");
    if (!localAppData.empty()) {
        vodkaRoots.push_back(localAppData + L"\\AmericasLauncher\\sources\\vodka");
        vodkaRoots.push_back(localAppData + L"\\AmericasLauncher\\vodka");
    }
    for (const auto& root : vodkaRoots) {
        const std::wstring exe = resolveVodkaExeInRoot(root);
        if (!exe.empty()) {
            out.vodkaExe = exe;
            out.runnerDir = parentOf(exe);
            foundAny = true;
            break;
        }
    }
    return foundAny;
}

void refreshSetupStatus(DetectedSetup& setup) {
    if (!setup.vodkaExe.empty()) {
        if (isDir(setup.vodkaExe)) {
            const std::wstring resolved = resolveVodkaExeInRoot(setup.vodkaExe);
            if (!resolved.empty()) setup.vodkaExe = resolved;
        }
        setup.vodkaFound = isFile(setup.vodkaExe);
        setup.runnerDir = setup.vodkaFound ? parentOf(setup.vodkaExe) : setup.runnerDir;
    } else {
        setup.vodkaFound = false;
    }

    if (!setup.gameExe.empty() && isFile(setup.gameExe)) {
        setup.gameDir = parentOf(setup.gameExe);
        setup.gameFound = true;
    } else if (!setup.gameDir.empty()) {
        const std::wstring probed = probeGameExeInFolder(setup.gameDir);
        if (!probed.empty()) {
            setup.gameExe = probed;
            setup.gameDir = parentOf(probed);
            setup.gameFound = true;
        } else {
            setup.gameFound = isDir(setup.gameDir);
        }
    } else {
        setup.gameFound = false;
    }

    if (setup.americasLauncherExe.empty() && !setup.gameDir.empty()) {
        const std::wstring al = parentOf(setup.gameDir) + L"\\AmericasLauncher.exe";
        if (isFile(al)) setup.americasLauncherExe = al;
    }

    // Derive modsDir if empty: LARP_MODS_DIR overrides VODKA's default <runnerDir>\mods.
    if (setup.modsDir.empty()) {
        const std::wstring larpMods = envW(L"LARP_MODS_DIR");
        if (!larpMods.empty()) setup.modsDir = larpMods;
        else if (!setup.runnerDir.empty()) setup.modsDir = setup.runnerDir + L"\\mods";
    }
    setup.modsExists = isDir(setup.modsDir);
}

DetectedSetup detectVodkaSetup(const InstallerConfig* saved, const std::wstring& overrideModsDir) {
    DetectedSetup s;
    const std::wstring localApp = envW(L"LOCALAPPDATA");

    // 1. Running vodka.exe process (highest confidence when launched from game).
    const std::wstring running = findRunningVodkaExe();
    if (!running.empty()) {
        s.vodkaExe = running;
        s.runnerDir = parentOf(running);
        s.detectedFrom = "running-process";
    }

    // 2. AmericasLauncher config.json (provides both GameFolder/GameExe and VODKA path).
    if (!localApp.empty()) {
        const std::wstring alCfg = localApp + L"\\AmericasLauncher\\config.json";
        DetectedSetup al;
        if (parseAmericasLauncherConfig(alCfg, localApp, al)) {
            if (s.vodkaExe.empty() && !al.vodkaExe.empty()) {
                s.vodkaExe = al.vodkaExe;
                s.runnerDir = al.runnerDir;
                s.detectedFrom = "americas-launcher";
            }
            if (s.gameDir.empty() && !al.gameDir.empty()) {
                s.gameDir = al.gameDir;
                s.gameExe = al.gameExe;
            }
            if (s.americasLauncherExe.empty()) s.americasLauncherExe = al.americasLauncherExe;
        }
    }

    // 3. Saved installer config (fills any missing or user-customized paths).
    if (saved) {
        if (s.vodkaExe.empty() && !saved->vodkaExe.empty() && isFile(saved->vodkaExe)) {
            s.vodkaExe = saved->vodkaExe;
            s.runnerDir = parentOf(s.vodkaExe);
            if (s.detectedFrom.empty()) s.detectedFrom = "saved";
        }
        if (s.gameDir.empty() && !saved->gameDir.empty() && isDir(saved->gameDir)) {
            s.gameDir = saved->gameDir;
        }
        if (s.modsDir.empty() && !saved->modsDir.empty()) {
            s.modsDir = saved->modsDir;
        }
    }

    // 4. Explicit override (--mods) or environment overrides (LARP_MODS_DIR, LUZ_MODS).
    if (!overrideModsDir.empty()) {
        s.modsDir = overrideModsDir;
        if (s.vodkaExe.empty()) {
            const std::wstring maybeVodka = resolveVodkaExeInRoot(parentOf(overrideModsDir));
            if (!maybeVodka.empty()) {
                s.vodkaExe = maybeVodka;
                s.runnerDir = parentOf(maybeVodka);
            }
        }
    } else if (s.modsDir.empty()) {
        if (const std::wstring larp = envW(L"LARP_MODS_DIR"); !larp.empty()) {
            s.modsDir = larp;
            if (s.detectedFrom.empty()) s.detectedFrom = "env";
        } else if (const std::wstring luzMods = envW(L"LUZ_MODS"); !luzMods.empty()) {
            s.modsDir = luzMods;
            if (s.detectedFrom.empty()) s.detectedFrom = "env";
        }
    }

    // 5. Fast targeted scan of common paths if VODKA or game folder is still missing.
    if (s.vodkaExe.empty()) {
        const std::wstring userProfile = envW(L"USERPROFILE");
        std::vector<std::wstring> probes;
        if (!localApp.empty()) probes.push_back(localApp + L"\\vodka");
        if (!userProfile.empty()) {
            probes.push_back(userProfile + L"\\Desktop\\vodka");
            probes.push_back(userProfile + L"\\Downloads\\vodka");
        }
        for (const wchar_t* drive : {L"C:\\", L"D:\\", L"E:\\"}) {
            probes.push_back(std::wstring(drive) + L"Games\\vodka");
            probes.push_back(std::wstring(drive) + L"vodka");
        }
        for (const auto& p : probes) {
            const std::wstring exe = resolveVodkaExeInRoot(p);
            if (!exe.empty()) {
                s.vodkaExe = exe;
                s.runnerDir = parentOf(exe);
                if (s.detectedFrom.empty()) s.detectedFrom = "scan";
                break;
            }
        }
    }
    if (s.gameDir.empty()) {
        for (const wchar_t* drive : {L"C:\\", L"D:\\", L"E:\\", L"F:\\"}) {
            const std::wstring base = std::wstring(drive) + L"Games";
            if (!isDir(base)) continue;
            std::error_code ec;
            for (const auto& entry : fs::directory_iterator(base, ec)) {
                if (!entry.is_directory()) continue;
                const std::wstring found = probeGameExeInFolder(entry.path().wstring());
                if (!found.empty()) {
                    s.gameExe = found;
                    s.gameDir = parentOf(found);
                    break;
                }
            }
            if (!s.gameDir.empty()) break;
        }
    }

    refreshSetupStatus(s);
    return s;
}

std::wstring installerConfigPath() {
    const std::wstring local = envW(L"LOCALAPPDATA");
    return local.empty() ? L"installer.json" : (local + L"\\Luz\\installer.json");
}

bool loadInstallerConfig(InstallerConfig& out, const std::wstring& path) {
    const std::wstring p = path.empty() ? installerConfigPath() : path;
    const std::string body = readTextFile(p);
    if (body.empty()) return false;
    Json j;
    if (!parseJson(body, j, nullptr) || j.type != Json::Type::Object) return false;
    out.vodkaExe = utf8ToWide(j.str("vodkaExe"));
    out.gameDir = utf8ToWide(j.str("gameDir"));
    out.modsDir = utf8ToWide(j.str("modsDir"));
    out.language = j.str("language", "auto");
    if (const Json* pre = j.get("includePrerelease"); pre && pre->type == Json::Type::Bool)
        out.includePrerelease = pre->boolean;
    if (const Json* desk = j.get("desktopShortcut"); desk && desk->type == Json::Type::Bool)
        out.desktopShortcut = desk->boolean;
    return true;
}

bool saveInstallerConfig(const InstallerConfig& cfg, const std::wstring& path) {
    const std::wstring p = path.empty() ? installerConfigPath() : path;
    std::string out = "{\n";
    out += "  \"vodkaExe\": " + jsonQuote(wideToUtf8(cfg.vodkaExe)) + ",\n";
    out += "  \"gameDir\": " + jsonQuote(wideToUtf8(cfg.gameDir)) + ",\n";
    out += "  \"modsDir\": " + jsonQuote(wideToUtf8(cfg.modsDir)) + ",\n";
    out += "  \"language\": " + jsonQuote(cfg.language) + ",\n";
    out += std::string("  \"includePrerelease\": ") + (cfg.includePrerelease ? "true" : "false") + ",\n";
    out += std::string("  \"desktopShortcut\": ") + (cfg.desktopShortcut ? "true" : "false") + "\n";
    out += "}\n";
    return writeTextFile(p, out);
}

}  // namespace luz::inst
