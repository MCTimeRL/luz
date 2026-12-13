#include "core/catalog.h"

#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <set>

#include "core/json.h"

namespace luz {

namespace {

std::string readFileUtf8(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 8 * 1024 * 1024) {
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

bool writeFileAtomic(const std::wstring& path, std::string_view content) {
    const size_t slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(path.substr(0, slash)), ec);
    }
    const std::wstring tmp = path + L".tmp." + std::to_wstring(GetCurrentProcessId());
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    const BOOL ok = content.empty() ||
                    (WriteFile(h, content.data(), static_cast<DWORD>(content.size()), &wrote, nullptr) &&
                     wrote == content.size());
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

bool fileExists(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool isNumericIdent(std::string_view s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}

std::vector<std::string_view> splitDots(std::string_view s) {
    std::vector<std::string_view> parts;
    size_t start = 0;
    while (start <= s.size()) {
        size_t dot = s.find('.', start);
        if (dot == std::string_view::npos) {
            parts.push_back(s.substr(start));
            break;
        }
        parts.push_back(s.substr(start, dot - start));
        start = dot + 1;
    }
    return parts;
}

bool parseBoolField(const Json& obj, std::string_view key, bool fallback = false) {
    const Json* v = obj.get(key);
    return v && v->type == Json::Type::Bool ? v->boolean : fallback;
}

uint64_t parseU64Field(const Json& obj, std::string_view key, uint64_t fallback = 0) {
    const Json* v = obj.get(key);
    if (!v || v->type != Json::Type::Number || v->number < 0) return fallback;
    return static_cast<uint64_t>(v->number);
}

std::string envString(const wchar_t* name) {
    wchar_t buf[1024]{};
    DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    if (!n || n >= std::size(buf)) return {};
    return wideToUtf8(std::wstring_view(buf, n));
}

std::wstring envWide(const wchar_t* name) {
    wchar_t buf[1024]{};
    DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    if (!n || n >= std::size(buf)) return {};
    return std::wstring(buf, n);
}

}  // namespace

std::wstring utf8ToWide(std::string_view s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string wideToUtf8(std::wstring_view w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::string utcNowIso() {
    SYSTEMTIME st{};
    GetSystemTime(&st);
    char buf[32]{};
    snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02uZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
             st.wSecond);
    return buf;
}

// ---- SemVer ------------------------------------------------------------------------------------------------------

SemVer parseVersion(std::string_view text) {
    SemVer v;
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    if (!text.empty() && (text.front() == 'v' || text.front() == 'V')) text.remove_prefix(1);
    if (text.empty()) return v;

    // Strip +build metadata.
    const size_t plus = text.find('+');
    if (plus != std::string_view::npos) text = text.substr(0, plus);

    // Split optional -prerelease.
    const size_t dash = text.find('-');
    std::string_view core = dash == std::string_view::npos ? text : text.substr(0, dash);
    if (dash != std::string_view::npos) v.prerelease = std::string(text.substr(dash + 1));

    const auto nums = splitDots(core);
    if (nums.empty() || nums.size() > 3) return {};
    int parts[3] = {0, 0, 0};
    for (size_t i = 0; i < nums.size(); ++i) {
        if (!isNumericIdent(nums[i])) return {};
        parts[i] = std::atoi(std::string(nums[i]).c_str());
    }
    v.major = parts[0];
    v.minor = parts[1];
    v.patch = parts[2];
    v.valid = true;
    return v;
}

int compareVersion(const SemVer& a, const SemVer& b) {
    if (!a.valid && !b.valid) return 0;
    if (!a.valid) return -1;
    if (!b.valid) return 1;
    if (a.major != b.major) return a.major < b.major ? -1 : 1;
    if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
    if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
    if (a.prerelease.empty() && b.prerelease.empty()) return 0;
    if (a.prerelease.empty()) return 1;   // stable > prerelease
    if (b.prerelease.empty()) return -1;  // prerelease < stable

    const auto pa = splitDots(a.prerelease);
    const auto pb = splitDots(b.prerelease);
    const size_t n = std::min(pa.size(), pb.size());
    for (size_t i = 0; i < n; ++i) {
        if (pa[i] == pb[i]) continue;
        const bool na = isNumericIdent(pa[i]), nb = isNumericIdent(pb[i]);
        if (na && nb) {
            const long long va = std::strtoll(std::string(pa[i]).c_str(), nullptr, 10);
            const long long vb = std::strtoll(std::string(pb[i]).c_str(), nullptr, 10);
            if (va != vb) return va < vb ? -1 : 1;
            continue;
        }
        if (na != nb) return na ? -1 : 1;  // numeric < alphanumeric per SemVer 2.0.0
        return pa[i] < pb[i] ? -1 : 1;
    }
    if (pa.size() != pb.size()) return pa.size() < pb.size() ? -1 : 1;
    return 0;
}

bool isNewerVersion(std::string_view candidate, std::string_view current) {
    const SemVer c = parseVersion(candidate);
    const SemVer h = parseVersion(current);
    if (!c.valid) return false;
    if (!h.valid) return true;
    return compareVersion(c, h) > 0;
}

bool satisfiesMinVersion(std::string_view have, std::string_view minRequired) {
    if (minRequired.empty()) return true;
    const SemVer h = parseVersion(have);
    const SemVer m = parseVersion(minRequired);
    if (!m.valid) return true;
    if (!h.valid) return false;
    return compareVersion(h, m) >= 0;
}

// ---- Catalog -----------------------------------------------------------------------------------------------------

const ComponentRelease* CatalogComponent::latestRelease(bool includePrerelease) const {
    const ComponentRelease* best = nullptr;
    SemVer bestVer;
    for (const auto& r : releases) {
        if (r.prerelease && !includePrerelease) continue;
        const SemVer v = parseVersion(r.version);
        if (!v.valid) continue;
        if (!best || compareVersion(v, bestVer) > 0) {
            best = &r;
            bestVer = v;
        }
    }
    return best;
}

const CatalogComponent* Catalog::find(std::string_view id) const {
    for (const auto& c : components)
        if (c.id == id) return &c;
    return nullptr;
}

bool parseCatalog(std::string_view jsonText, Catalog& out, std::string* err) {
    Json root;
    if (!parseJson(jsonText, root, err)) return false;
    if (root.type != Json::Type::Object) {
        if (err) *err = "catalog root must be an object";
        return false;
    }
    const Json* comps = root.get("components");
    if (!comps || comps->type != Json::Type::Array) {
        if (err) *err = "catalog missing 'components' array";
        return false;
    }

    Catalog parsed;
    if (const Json* sc = root.get("schema"); sc && sc->type == Json::Type::Number)
        parsed.schema = static_cast<int>(sc->number);
    parsed.generatedAt = root.str("generatedAt");

    for (const Json& item : comps->array) {
        if (item.type != Json::Type::Object) continue;
        CatalogComponent c;
        c.id = item.str("id");
        if (c.id.empty()) continue;
        c.name = item.str("name", c.id);
        c.repo = item.str("repo");
        c.summaryEn = item.str("summaryEn");
        c.summaryDe = item.str("summaryDe", c.summaryEn);
        c.installRoot = item.str("installRoot", "mods/Luz");
        c.primaryFile = item.str("primaryFile");
        c.manifestFile = item.str("manifestFile");
        c.required = parseBoolField(item, "required", false);
        c.defaultSelected = parseBoolField(item, "defaultSelected", false);
        c.restartRequired = parseBoolField(item, "restartRequired", false);

        if (const Json* rels = item.get("releases"); rels && rels->type == Json::Type::Array) {
            for (const Json& rj : rels->array) {
                if (rj.type != Json::Type::Object) continue;
                ComponentRelease r;
                r.version = rj.str("version");
                if (r.version.empty()) continue;
                r.prerelease = parseBoolField(rj, "prerelease", !parseVersion(r.version).prerelease.empty());
                r.downloadUrl = rj.str("downloadUrl");
                r.sha256 = rj.str("sha256");
                std::transform(r.sha256.begin(), r.sha256.end(), r.sha256.begin(),
                               [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                r.size = parseU64Field(rj, "size", 0);
                r.releaseUrl = rj.str("releaseUrl");
                r.changelogEn = rj.str("changelogEn");
                r.changelogDe = rj.str("changelogDe", r.changelogEn);
                if (const Json* deps = rj.get("depends"); deps && deps->type == Json::Type::Array) {
                    for (const Json& dj : deps->array) {
                        if (dj.type != Json::Type::Object) continue;
                        Dependency d;
                        d.id = dj.str("id");
                        d.minVersion = dj.str("minVersion");
                        if (!d.id.empty()) r.depends.push_back(std::move(d));
                    }
                }
                c.releases.push_back(std::move(r));
            }
        }
        parsed.components.push_back(std::move(c));
    }

    out = std::move(parsed);
    return true;
}

// ---- Installed state ---------------------------------------------------------------------------------------------

const InstalledComponent* InstalledState::find(std::string_view id) const {
    for (const auto& c : components)
        if (c.id == id) return &c;
    return nullptr;
}

InstalledComponent* InstalledState::findMut(std::string_view id) {
    for (auto& c : components)
        if (c.id == id) return &c;
    return nullptr;
}

InstalledState loadInstalledState(const std::wstring& modsDir, std::string_view currentLuzVersion,
                                  std::string_view currentHookVersion) {
    InstalledState state;
    state.modsDir = wideToUtf8(modsDir);
    if (modsDir.empty()) return state;

    const std::wstring homeDir = modsDir + L"\\Luz";
    const std::wstring jsonPath = homeDir + L"\\settings\\installed.json";
    const std::string text = readFileUtf8(jsonPath);
    Json root;
    if (!text.empty() && parseJson(text, root, nullptr) && root.type == Json::Type::Object) {
        state.runner = root.str("runner", "vodka");
        if (!root.str("modsDir").empty()) state.modsDir = root.str("modsDir");
        state.gameDir = root.str("gameDir");
        state.vodkaExe = root.str("vodkaExe");
        if (const Json* comps = root.get("components"); comps && comps->type == Json::Type::Array) {
            for (const Json& cj : comps->array) {
                if (cj.type != Json::Type::Object) continue;
                InstalledComponent ic;
                ic.id = cj.str("id");
                if (ic.id.empty()) continue;
                ic.version = cj.str("version");
                ic.sha256 = cj.str("sha256");
                ic.installedAt = cj.str("installedAt");
                ic.managed = true;
                if (const Json* fs = cj.get("files"); fs && fs->type == Json::Type::Array) {
                    for (const Json& fj : fs->array)
                        if (fj.type == Json::Type::String && !fj.string.empty()) ic.files.push_back(fj.string);
                }
                state.components.push_back(std::move(ic));
            }
        }
    }

    // Reconcile known Luz family files on disk (handles manual ZIP installs and manual deletions).
    struct KnownProbe {
        const char* id;
        const wchar_t* relBinary;
        const wchar_t* relManifest;
        std::string_view fallbackVersion;
    };
    const KnownProbe probes[] = {
        {"luzhook", L"LuzHook.dll", L"Luz\\LuzHook.luz.json", currentHookVersion},
        {"luz", L"Luz\\Luz.asi", nullptr, currentLuzVersion},
        {"luzmenu", L"Luz\\LuzMenu.asi", L"Luz\\LuzMenu.luz.json", {}},
        {"luzlink", L"Luz\\LuzLink.asi", L"Luz\\LuzLink.luz.json", {}},
    };

    for (const auto& p : probes) {
        const std::wstring binOn = modsDir + L"\\" + p.relBinary;
        const std::wstring binOff = binOn + L".off";
        const bool present = fileExists(binOn) || fileExists(binOff);
        InstalledComponent* existing = state.findMut(p.id);
        if (!present) {
            if (existing) {
                state.components.erase(
                    std::remove_if(state.components.begin(), state.components.end(),
                                   [&](const InstalledComponent& c) { return c.id == p.id; }),
                    state.components.end());
            }
            continue;
        }
        std::string detectedVer;
        if (p.relManifest) {
            ManifestInfo mi;
            if (readManifestInfo(modsDir + L"\\" + p.relManifest, mi, nullptr) && !mi.version.empty())
                detectedVer = mi.version;
        }
        if (detectedVer.empty() && !p.fallbackVersion.empty()) detectedVer = std::string(p.fallbackVersion);

        if (!existing) {
            InstalledComponent ic;
            ic.id = p.id;
            ic.version = detectedVer.empty() ? "0.0.0" : detectedVer;
            ic.managed = false;
            ic.files.push_back(wideToUtf8(p.relBinary));
            if (p.relManifest && fileExists(modsDir + L"\\" + p.relManifest))
                ic.files.push_back(wideToUtf8(p.relManifest));
            state.components.push_back(std::move(ic));
        } else if (!detectedVer.empty() && !parseVersion(existing->version).valid) {
            existing->version = detectedVer;
        } else if (!detectedVer.empty() && !existing->managed) {
            existing->version = detectedVer;
        }
    }

    return state;
}

bool saveInstalledState(const std::wstring& modsDir, const InstalledState& state) {
    if (modsDir.empty()) return false;
    const std::wstring path = modsDir + L"\\Luz\\settings\\installed.json";
    std::string out = "{\n";
    out += "  \"schema\": 1,\n";
    out += "  \"runner\": " + jsonQuote(state.runner) + ",\n";
    out += "  \"modsDir\": " + jsonQuote(state.modsDir.empty() ? wideToUtf8(modsDir) : state.modsDir) + ",\n";
    out += "  \"gameDir\": " + jsonQuote(state.gameDir) + ",\n";
    out += "  \"vodkaExe\": " + jsonQuote(state.vodkaExe) + ",\n";
    out += "  \"components\": [\n";
    for (size_t i = 0; i < state.components.size(); ++i) {
        const auto& c = state.components[i];
        out += "    {\n";
        out += "      \"id\": " + jsonQuote(c.id) + ",\n";
        out += "      \"version\": " + jsonQuote(c.version) + ",\n";
        out += "      \"sha256\": " + jsonQuote(c.sha256) + ",\n";
        out += "      \"installedAt\": " + jsonQuote(c.installedAt) + ",\n";
        out += "      \"files\": [";
        for (size_t j = 0; j < c.files.size(); ++j) {
            if (j) out += ", ";
            out += jsonQuote(c.files[j]);
        }
        out += "]\n";
        out += i + 1 < state.components.size() ? "    },\n" : "    }\n";
    }
    out += "  ]\n";
    out += "}\n";
    return writeFileAtomic(path, out);
}

// ---- Available updates -------------------------------------------------------------------------------------------

std::vector<UpdateItem> computeAvailableUpdates(const Catalog& cat, const InstalledState& installed,
                                                bool includePrerelease) {
    std::vector<UpdateItem> updates;
    std::set<std::string> alreadyAdded;

    auto addUpdate = [&](const CatalogComponent& cc, const ComponentRelease& rel, const std::string& haveVer,
                         bool byDep) {
        if (!alreadyAdded.insert(cc.id).second) return;
        UpdateItem u;
        u.id = cc.id;
        u.name = cc.name;
        u.installedVersion = haveVer;
        u.latestVersion = rel.version;
        u.prerelease = rel.prerelease;
        u.restartRequired = cc.restartRequired;
        u.pulledByDependency = byDep;
        u.changelogEn = rel.changelogEn;
        u.changelogDe = rel.changelogDe;
        updates.push_back(std::move(u));
    };

    for (const auto& inst : installed.components) {
        const CatalogComponent* cc = cat.find(inst.id);
        if (!cc) continue;
        const ComponentRelease* rel = cc->latestRelease(includePrerelease);
        if (!rel) continue;
        if (isNewerVersion(rel->version, inst.version)) {
            addUpdate(*cc, *rel, inst.version, false);
        }
    }

    // Ensure dependency minVersion constraints for every update are also pulled in.
    bool changed = true;
    while (changed) {
        changed = false;
        const size_t count = updates.size();
        for (size_t i = 0; i < count; ++i) {
            const CatalogComponent* cc = cat.find(updates[i].id);
            if (!cc) continue;
            const ComponentRelease* rel = cc->latestRelease(includePrerelease);
            if (!rel) continue;
            for (const auto& dep : rel->depends) {
                if (alreadyAdded.count(dep.id)) continue;
                const InstalledComponent* depInst = installed.find(dep.id);
                const std::string haveVer = depInst ? depInst->version : "";
                if (!depInst || !satisfiesMinVersion(haveVer, dep.minVersion)) {
                    const CatalogComponent* depCat = cat.find(dep.id);
                    const ComponentRelease* depRel = depCat ? depCat->latestRelease(includePrerelease) : nullptr;
                    if (depCat && depRel) {
                        addUpdate(*depCat, *depRel, haveVer, true);
                        changed = true;
                    }
                }
            }
        }
    }

    // Sort: required / luzhook first so restart-requiring base updates show up clearly at the top.
    std::stable_sort(updates.begin(), updates.end(), [](const UpdateItem& a, const UpdateItem& b) {
        if (a.restartRequired != b.restartRequired) return a.restartRequired;
        if (a.id == "luzhook") return true;
        if (b.id == "luzhook") return false;
        return a.id < b.id;
    });

    return updates;
}

// ---- Runtime session bridge --------------------------------------------------------------------------------------

bool writeRuntimeSession(const std::wstring& homeDir, const RuntimeSession& s) {
    if (homeDir.empty()) return false;
    const std::wstring path = homeDir + L"\\settings\\runtime-session.json";
    std::string out = "{\n";
    out += "  \"pid\": " + std::to_string(s.pid) + ",\n";
    out += "  \"hwnd\": " + std::to_string(s.hwnd) + ",\n";
    out += "  \"exePath\": " + jsonQuote(s.exePath) + ",\n";
    out += "  \"commandLine\": " + jsonQuote(s.commandLine) + ",\n";
    out += "  \"workingDir\": " + jsonQuote(s.workingDir) + ",\n";
    out += "  \"modsDir\": " + jsonQuote(s.modsDir) + ",\n";
    out += "  \"homeDir\": " + jsonQuote(s.homeDir) + ",\n";
    out += "  \"hookVersion\": " + jsonQuote(s.hookVersion) + ",\n";
    out += "  \"reloadEvent\": " + jsonQuote(s.reloadEvent) + ",\n";
    out += "  \"exitEvent\": " + jsonQuote(s.exitEvent) + ",\n";
    out += "  \"startedAt\": " + jsonQuote(s.startedAt) + "\n";
    out += "}\n";
    return writeFileAtomic(path, out);
}

bool readRuntimeSession(const std::wstring& homeDir, RuntimeSession& out) {
    if (homeDir.empty()) return false;
    const std::string text = readFileUtf8(homeDir + L"\\settings\\runtime-session.json");
    if (text.empty()) return false;
    Json j;
    if (!parseJson(text, j, nullptr) || j.type != Json::Type::Object) return false;
    RuntimeSession s;
    s.pid = static_cast<uint32_t>(parseU64Field(j, "pid", 0));
    s.hwnd = parseU64Field(j, "hwnd", 0);
    s.exePath = j.str("exePath");
    s.commandLine = j.str("commandLine");
    s.workingDir = j.str("workingDir");
    s.modsDir = j.str("modsDir");
    s.homeDir = j.str("homeDir");
    s.hookVersion = j.str("hookVersion");
    s.reloadEvent = j.str("reloadEvent");
    s.exitEvent = j.str("exitEvent");
    s.startedAt = j.str("startedAt");
    if (s.pid == 0) return false;
    out = std::move(s);
    return true;
}

bool isProcessAlive(uint32_t pid) {
    if (!pid) return false;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return false;
    DWORD code = 0;
    const bool alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return alive;
}

// ---- HTTP fetch & update cache -----------------------------------------------------------------------------------

bool fetchUrlText(const std::wstring& url, std::string& out, std::string* err, int timeoutMs) {
    out.clear();
    if (url.rfind(L"file://", 0) == 0) {
        std::wstring p = url.substr(7);
        if (p.size() >= 3 && p[0] == L'/' && p[2] == L':') p.erase(0, 1);
        for (wchar_t& ch : p)
            if (ch == L'/') ch = L'\\';
        out = readFileUtf8(p);
        if (out.empty()) {
            if (err) *err = "could not read local file URL";
            return false;
        }
        return true;
    }

    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256]{};
    wchar_t path[2048]{};
    parts.lpszHostName = host;
    parts.dwHostNameLength = static_cast<DWORD>(std::size(host));
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts)) {
        if (err) *err = "invalid URL";
        return false;
    }

    HINTERNET session = WinHttpOpen(L"Luz/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        if (err) *err = "WinHttpOpen failed";
        return false;
    }
    WinHttpSetTimeouts(session, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

    HINTERNET conn = WinHttpConnect(session, host, parts.nPort, 0);
    if (!conn) {
        WinHttpCloseHandle(session);
        if (err) *err = "WinHttpConnect failed";
        return false;
    }

    const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET req = WinHttpOpenRequest(conn, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       flags);
    if (!req) {
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        if (err) *err = "WinHttpOpenRequest failed";
        return false;
    }

    DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));

    const wchar_t* headers = L"Accept: application/json\r\nCache-Control: no-cache\r\n";
    BOOL ok = WinHttpSendRequest(req, headers, static_cast<DWORD>(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
              WinHttpReceiveResponse(req, nullptr);
    DWORD status = 0;
    DWORD statusLen = sizeof(status);
    if (ok) WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusLen, WINHTTP_NO_HEADER_INDEX);

    if (!ok || status < 200 || status >= 300) {
        if (err) *err = ok ? ("HTTP " + std::to_string(status)) : "network request failed";
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        return false;
    }

    constexpr size_t kMaxBytes = 2 * 1024 * 1024;
    char buf[8192];
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req, &avail) || avail == 0) break;
        while (avail > 0) {
            const DWORD want = std::min<DWORD>(avail, sizeof(buf));
            DWORD got = 0;
            if (!WinHttpReadData(req, buf, want, &got) || got == 0) {
                avail = 0;
                break;
            }
            if (out.size() + got > kMaxBytes) {
                if (err) *err = "catalog exceeds size limit";
                WinHttpCloseHandle(req);
                WinHttpCloseHandle(conn);
                WinHttpCloseHandle(session);
                return false;
            }
            out.append(buf, got);
            avail -= got;
        }
    }

    WinHttpCloseHandle(req);
    WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
    return !out.empty();
}

bool fetchCatalog(Catalog& out, std::string* rawJson, std::string* err, const std::wstring& overrideUrl,
                  int timeoutMs) {
    std::vector<std::wstring> urls;
    if (!overrideUrl.empty()) {
        urls.push_back(overrideUrl);
    } else if (const std::wstring envUrl = envWide(L"LUZ_CATALOG_URL"); !envUrl.empty()) {
        urls.push_back(envUrl);
    } else {
        urls.push_back(kCatalogUrlPrimary);
        urls.push_back(kCatalogUrlFallback);
    }

    std::string lastErr;
    for (const auto& u : urls) {
        std::string body;
        std::string fetchErr;
        if (!fetchUrlText(u, body, &fetchErr, timeoutMs)) {
            lastErr = fetchErr;
            continue;
        }
        Catalog parsed;
        if (!parseCatalog(body, parsed, &fetchErr)) {
            lastErr = fetchErr;
            continue;
        }
        out = std::move(parsed);
        if (rawJson) *rawJson = std::move(body);
        return true;
    }
    if (err) *err = lastErr.empty() ? "could not fetch catalog" : lastErr;
    return false;
}

bool saveUpdateCache(const std::wstring& homeDir, std::string_view rawCatalogJson) {
    if (homeDir.empty() || rawCatalogJson.empty()) return false;
    return writeFileAtomic(homeDir + L"\\settings\\update-cache.json", rawCatalogJson);
}

bool loadUpdateCache(const std::wstring& homeDir, Catalog& out) {
    if (homeDir.empty()) return false;
    const std::string text = readFileUtf8(homeDir + L"\\settings\\update-cache.json");
    if (text.empty()) return false;
    return parseCatalog(text, out, nullptr);
}

std::wstring findInstalledLuzInstaller() {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Luz", 0, KEY_READ, &key) == ERROR_SUCCESS) {
        wchar_t buf[MAX_PATH * 2]{};
        DWORD bytes = sizeof(buf);
        DWORD type = 0;
        const LONG rc = RegQueryValueExW(key, L"InstallerPath", nullptr, &type, reinterpret_cast<LPBYTE>(buf), &bytes);
        RegCloseKey(key);
        if (rc == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && buf[0]) {
            std::wstring p(buf);
            if (fileExists(p)) return p;
        }
    }
    const std::wstring local = envWide(L"LOCALAPPDATA");
    if (!local.empty()) {
        const std::wstring def = local + L"\\Luz\\LuzInstaller.exe";
        if (fileExists(def)) return def;
    }
    return {};
}

}  // namespace luz
