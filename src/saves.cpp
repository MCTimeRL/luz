// Save-game backups: copies of the game's whole save folder in mods\Luz\saves, so a mod, a story jump or a cheat that
// spoils a save can be undone.
//
// - When the game starts (DllMain, before the game reads its saves): a backup if the saves changed since the last
//   one; first a restore Luz asked for at the last session (savesRestore), with the saves it replaces kept beside
//   them as saves-before-luz-<time>.
// - Before the console's story jumps (flow pass / post / jump / arm) and cash: one, at most every 2 minutes.
// - Plugins: savesBackup before a risky action, getSaveBackups to list them, savesRestore to undo at the next start.
//
// Where the saves are: settings\LuzHook.ini saves=PATH, else <LARP_DATA_DIR>\7952987A\saves (the layer's data folder;
// VODKA and larp: %LOCALAPPDATA%\larp\data, darner: %LOCALAPPDATA%\darner\data).
#define LUZHOOK_BUILDING
#include <windows.h>
#include <share.h>

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "core.h"
#include "../sdk/inc/main.h"

namespace {

constexpr const wchar_t* kTitle = L"7952987A";
constexpr size_t kKeep = 20;
std::wstring g_saves;   // the game's save folder ("" when not found)
std::wstring g_backups; // mods\Luz\saves
std::mutex g_lock;
ULONGLONG g_lastAuto;

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

bool isDir(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) && !(a & FILE_ATTRIBUTE_REPARSE_POINT);
}

std::wstring stamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t b[32];
    swprintf_s(b, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return b;
}

// A folder name from a reason: letters, digits and - only.
std::wstring clean(const std::string& reason) {
    std::wstring r;
    for (char c : reason) {
        if (isalnum(static_cast<unsigned char>(c))) r += static_cast<wchar_t>(c);
        else if (!r.empty() && r.back() != L'-') r += L'-';
        if (r.size() >= 40) break;
    }
    while (!r.empty() && r.back() == L'-') r.pop_back();
    return r.empty() ? L"manual" : r;
}

// Copies the tree FROM into TO (made). Counts files and bytes; false on any failure.
bool copyTree(const std::wstring& from, const std::wstring& to, size_t& files, uint64_t& bytes, const wchar_t* skip = nullptr) {
    if (!CreateDirectoryW(to.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        const std::wstring name = fd.cFileName;
        if (name == L"." || name == L".." || (skip && name == skip) || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ok = copyTree(from + L"\\" + name, to + L"\\" + name, files, bytes) && ok;
        } else if (CopyFileW((from + L"\\" + name).c_str(), (to + L"\\" + name).c_str(), FALSE)) {
            files++;
            bytes += (static_cast<uint64_t>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
        } else {
            ok = false;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

void removeTree(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = fd.cFileName;
            if (name == L"." || name == L"..") continue;
            const std::wstring p = dir + L"\\" + name;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) removeTree(p);
            else DeleteFileW(p.c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

// What the save folder holds, as a line per file (path, size, time): two equal fingerprints, nothing changed.
void fingerprint(const std::wstring& dir, const std::wstring& rel, std::wstring& out) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    std::vector<std::wstring> lines;
    do {
        const std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            fingerprint(dir + L"\\" + name, rel + name + L"/", out);
        } else {
            wchar_t b[64];
            swprintf_s(b, L" %u %u%u\n", fd.nFileSizeLow, fd.ftLastWriteTime.dwHighDateTime, fd.ftLastWriteTime.dwLowDateTime);
            lines.push_back(rel + name + b);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(lines.begin(), lines.end());
    for (auto& l : lines) out += l;
}

std::vector<std::wstring> backupNames() {  // newest first
    std::vector<std::wstring> v;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((g_backups + L"\\2*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return v;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) v.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(v.rbegin(), v.rend());
    return v;
}

std::string readSmall(const std::wstring& path) {
    std::string s;
    if (FILE* f = _wfsopen(path.c_str(), L"rb", _SH_DENYNO)) {
        char b[4096];
        size_t n;
        while ((n = fread(b, 1, sizeof(b), f)) > 0 && s.size() < (1 << 20)) s.append(b, n);
        fclose(f);
    }
    return s;
}

void writeSmall(const std::wstring& path, const std::string& s) {
    if (FILE* f = _wfsopen(path.c_str(), L"wb", _SH_DENYWR)) {
        fwrite(s.data(), 1, s.size(), f);
        fclose(f);
    }
}

// Under g_lock.
std::string backupLocked(const std::string& reason) {
    if (g_saves.empty() || !isDir(g_saves)) return "";
    CreateDirectoryW(g_backups.c_str(), nullptr);
    const std::wstring name = stamp() + L"-" + clean(reason);
    const std::wstring to = g_backups + L"\\" + name;
    size_t files = 0;
    uint64_t bytes = 0;
    if (!copyTree(g_saves, to, files, bytes)) {
        removeTree(to);
        lhLog("saves: backup \"%s\" failed (a file could not be copied); nothing kept", reason.c_str());
        return "";
    }
    std::wstring fp;
    fingerprint(g_saves, L"", fp);
    writeSmall(to + L"\\luz-backup.txt", "reason=" + reason + "\nfrom=" + narrow(g_saves) + "\nfiles=" + std::to_string(files) +
                                             "\nbytes=" + std::to_string(bytes) + "\n");
    writeSmall(g_backups + L"\\fingerprint.txt", narrow(fp));
    std::vector<std::wstring> all = backupNames();
    for (size_t i = kKeep; i < all.size(); i++) removeTree(g_backups + L"\\" + all[i]);
    lhLog("saves: backup %ls (%zu files, %llu bytes)", name.c_str(), files, static_cast<unsigned long long>(bytes));
    return narrow(name);
}

std::wstring findSaves(const std::wstring& home) {
    wchar_t b[MAX_PATH] = L"";
    GetPrivateProfileStringW(L"LuzHook", L"saves", L"", b, MAX_PATH, (home + L"\\settings\\LuzHook.ini").c_str());
    if (*b) return b;
    if (GetEnvironmentVariableW(L"LARP_DATA_DIR", b, MAX_PATH) && *b) return std::wstring(b) + L"\\" + kTitle + L"\\saves";
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", b, MAX_PATH)) return L"";
    const std::wstring local = b;
    wchar_t exe[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    _wcslwr_s(exe);
    const wchar_t* layer = wcsstr(exe, L"darner") ? L"darner" : L"larp";  // VODKA and the larp forks: larp
    return local + L"\\" + layer + L"\\data\\" + kTitle + L"\\saves";
}

}  // namespace

void savesBegin(const std::wstring& home) {
    std::lock_guard<std::mutex> lock(g_lock);
    g_backups = home + L"\\saves";
    g_saves = findSaves(home);
    if (!isDir(g_saves)) {
        lhLog("saves: no save folder at %ls (settings\\LuzHook.ini saves=PATH): no backups", g_saves.c_str());
        g_saves.clear();
        return;
    }
    // A restore asked for last session: now, before the game reads its saves.
    const std::string want = readSmall(g_backups + L"\\restore.txt");
    DeleteFileW((g_backups + L"\\restore.txt").c_str());
    std::string name = want.substr(0, want.find_first_of("\r\n"));
    if (!name.empty()) {
        const std::wstring from = g_backups + L"\\" + widen(name);
        const std::wstring kept = g_saves.substr(0, g_saves.find_last_of(L'\\')) + L"\\saves-before-luz-" + stamp();
        size_t files = 0;
        uint64_t bytes = 0;
        if (!isDir(from)) {
            lhLog("saves: restore of %s skipped: no such backup", name.c_str());
        } else if (!MoveFileExW(g_saves.c_str(), kept.c_str(), 0)) {
            lhLog("saves: restore of %s failed: the save folder could not be moved aside (error %lu)", name.c_str(), GetLastError());
        } else if (!copyTree(from, g_saves, files, bytes, L"luz-backup.txt")) {
            removeTree(g_saves);
            MoveFileExW(kept.c_str(), g_saves.c_str(), 0);
            lhLog("saves: restore of %s failed while copying; the saves are as they were", name.c_str());
        } else {
            lhLog("saves: restored %s (%zu files); the saves it replaced are in %ls", name.c_str(), files, kept.c_str());
            writeSmall(g_backups + L"\\restored.txt", name + "\n" + narrow(kept) + "\n");
        }
    }
    std::wstring now;
    fingerprint(g_saves, L"", now);
    if (narrow(now) != readSmall(g_backups + L"\\fingerprint.txt")) backupLocked("start");
    else lhLog("saves: unchanged since the last backup");
}

// Script thread: the console's risky commands back up first, at most every 2 minutes.
void savesBeforeRisk(const char* what) {
    const ULONGLONG now = GetTickCount64();
    if (g_lastAuto && now - g_lastAuto < 120000) return;
    g_lastAuto = now;
    savesBackup(what);
}

LH_API int savesBackup(const char* reason) {
    std::lock_guard<std::mutex> lock(g_lock);
    return backupLocked(reason && *reason ? reason : "manual").empty() ? 0 : 1;
}

LH_API int getSaveBackups(char* out, int cap) {
    std::lock_guard<std::mutex> lock(g_lock);
    std::string s;
    for (auto& n : backupNames()) {
        const std::string info = readSmall(g_backups + L"\\" + n + L"\\luz-backup.txt");
        const size_t r = info.find("reason=");
        s += narrow(n) + "\t" + (r == std::string::npos ? "" : info.substr(r + 7, info.find('\n', r) - r - 7)) + "\n";
    }
    if (out && cap > 0) {
        const int n = std::min(cap - 1, static_cast<int>(s.size()));
        memcpy(out, s.data(), n);
        out[n] = '\0';
    }
    return static_cast<int>(s.size());
}

LH_API int savesRestore(const char* name) {
    std::lock_guard<std::mutex> lock(g_lock);
    if (!name || !*name || strchr(name, '\\') || strchr(name, '/') || strstr(name, "..")) return 0;
    if (!name[0] || !isDir(g_backups + L"\\" + widen(name))) return 0;
    writeSmall(g_backups + L"\\restore.txt", std::string(name) + "\n");
    lhLog("saves: %s will be restored at the next game start", name);
    return 1;
}

LH_API int getSavesPath(char* out, int cap) {
    const std::string s = narrow(g_saves);
    if (out && cap > 0) {
        const int n = std::min(cap - 1, static_cast<int>(s.size()));
        memcpy(out, s.data(), n);
        out[n] = '\0';
    }
    return static_cast<int>(s.size());
}
