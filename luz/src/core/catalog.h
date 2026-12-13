// Shared catalog, SemVer, installed-state, runtime-session, and update-check core for both Luz (in-game) and
// LuzInstaller. No UI dependencies.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace luz {

inline constexpr const wchar_t* kCatalogUrlPrimary = L"https://acuteflower.github.io/luz/catalog.json";
inline constexpr const wchar_t* kCatalogUrlFallback =
    L"https://raw.githubusercontent.com/acuteflower/luz/main/docs/catalog.json";
inline constexpr const wchar_t* kLuzReleasesUrl = L"https://github.com/acuteflower/luz/releases";

// ---- SemVer 2.0.0 ------------------------------------------------------------------------------------------------

struct SemVer {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string prerelease;
    bool valid = false;
};

SemVer parseVersion(std::string_view text);
// Returns <0 if a < b, 0 if equal, >0 if a > b. Invalid versions sort below valid ones.
int compareVersion(const SemVer& a, const SemVer& b);
bool isNewerVersion(std::string_view candidate, std::string_view current);
bool satisfiesMinVersion(std::string_view have, std::string_view minRequired);

// ---- Catalog (docs/catalog.json) ---------------------------------------------------------------------------------

struct Dependency {
    std::string id;
    std::string minVersion;
};

struct ComponentRelease {
    std::string version;
    bool prerelease = false;
    std::string downloadUrl;
    std::string sha256;
    uint64_t size = 0;
    std::string releaseUrl;
    std::string changelogEn;
    std::string changelogDe;
    std::vector<Dependency> depends;
};

struct CatalogComponent {
    std::string id;            // "luzhook", "luz", "luzmenu", "luzlink", "installer"
    std::string name;          // display name
    std::string repo;          // "acuteflower/luz"
    std::string summaryEn;
    std::string summaryDe;
    std::string installRoot;   // "mods", "mods/Luz", "installer"
    std::string primaryFile;   // "LuzHook.dll", "Luz.asi", "LuzMenu.asi", "LuzLink.asi", "LuzInstaller.exe"
    std::string manifestFile;  // "LuzHook.luz.json", ...
    bool required = false;
    bool defaultSelected = false;
    bool restartRequired = false;
    std::vector<ComponentRelease> releases;

    const ComponentRelease* latestRelease(bool includePrerelease) const;
};

struct Catalog {
    int schema = 1;
    std::string generatedAt;
    std::vector<CatalogComponent> components;

    const CatalogComponent* find(std::string_view id) const;
};

bool parseCatalog(std::string_view jsonText, Catalog& out, std::string* err = nullptr);

// ---- Installed state (mods\Luz\settings\installed.json) ----------------------------------------------------------

struct InstalledComponent {
    std::string id;
    std::string version;
    std::string sha256;
    std::string installedAt;
    std::vector<std::string> files;  // paths relative to modsDir
    bool managed = false;
};

struct InstalledState {
    std::string runner = "vodka";
    std::string modsDir;
    std::string gameDir;
    std::string vodkaExe;
    std::vector<InstalledComponent> components;

    const InstalledComponent* find(std::string_view id) const;
    InstalledComponent* findMut(std::string_view id);
};

// Reads installed.json and reconciles with actual files/manifests in modsDir so manual ZIP installs are detected too.
InstalledState loadInstalledState(const std::wstring& modsDir, std::string_view currentLuzVersion = {},
                                  std::string_view currentHookVersion = {});
bool saveInstalledState(const std::wstring& modsDir, const InstalledState& state);

// ---- Available updates -------------------------------------------------------------------------------------------

struct UpdateItem {
    std::string id;
    std::string name;
    std::string installedVersion;
    std::string latestVersion;
    bool prerelease = false;
    bool restartRequired = false;
    bool pulledByDependency = false;
    std::string changelogEn;
    std::string changelogDe;
};

std::vector<UpdateItem> computeAvailableUpdates(const Catalog& cat, const InstalledState& installed,
                                                bool includePrerelease);

// ---- Runtime session bridge (mods\Luz\settings\runtime-session.json) ---------------------------------------------

struct RuntimeSession {
    uint32_t pid = 0;
    uint64_t hwnd = 0;
    std::string exePath;
    std::string commandLine;
    std::string workingDir;
    std::string modsDir;
    std::string homeDir;
    std::string hookVersion;
    std::string reloadEvent;
    std::string exitEvent;
    std::string startedAt;
};

bool writeRuntimeSession(const std::wstring& homeDir, const RuntimeSession& session);
bool readRuntimeSession(const std::wstring& homeDir, RuntimeSession& out);
bool isProcessAlive(uint32_t pid);

// ---- Update cache & HTTP fetch -----------------------------------------------------------------------------------

// Fetches UTF-8 text from https://, http:// (via WinHTTP) or file:// (for local/offline tests).
bool fetchUrlText(const std::wstring& url, std::string& out, std::string* err = nullptr, int timeoutMs = 5000);

// Fetches catalog.json from overrideUrl (or LUZ_CATALOG_URL env var), else primary Pages URL, else raw GitHub fallback.
bool fetchCatalog(Catalog& out, std::string* rawJson = nullptr, std::string* err = nullptr,
                  const std::wstring& overrideUrl = {}, int timeoutMs = 5000);

bool saveUpdateCache(const std::wstring& homeDir, std::string_view rawCatalogJson);
bool loadUpdateCache(const std::wstring& homeDir, Catalog& out);

// Returns full path to installed LuzInstaller.exe (HKCU\Software\Luz\InstallerPath or %LOCALAPPDATA%\Luz\LuzInstaller.exe),
// or empty string if not installed.
std::wstring findInstalledLuzInstaller();

// UTF-8 / wide helpers & UTC ISO-8601 timestamp.
std::wstring utf8ToWide(std::string_view s);
std::string wideToUtf8(std::wstring_view w);
std::string utcNowIso();

}  // namespace luz
