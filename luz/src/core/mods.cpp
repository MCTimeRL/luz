#include "core/mods.h"

#include <windows.h>

#include <algorithm>
#include <cwctype>

namespace luz {
namespace {

std::wstring lower(std::wstring s) {
    for (auto& c : s) c = static_cast<wchar_t>(towlower(c));
    return s;
}

bool endsWith(const std::wstring& s, const std::wstring& tail) {
    return s.size() >= tail.size() && lower(s.substr(s.size() - tail.size())) == tail;
}

}  // namespace

std::wstring ModFile::stem() const {
    size_t dot = name.find_last_of(L'.');
    return dot == std::wstring::npos ? name : name.substr(0, dot);
}

std::vector<ModFile> scanFolder(const std::wstring& dir, const std::wstring& hostFile, const std::wstring& selfFile) {
    std::vector<ModFile> mods;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return mods;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring file = fd.cFileName;
        bool off = endsWith(file, L".off");
        std::wstring name = off ? file.substr(0, file.size() - 4) : file;
        ModKind kind;
        if (endsWith(name, L".asi")) kind = ModKind::HookPlugin;
        else if (endsWith(name, L".dll")) kind = ModKind::LayerDll;
        else continue;
        bool locked = lower(name) == lower(hostFile) || lower(name) == lower(selfFile);
        mods.push_back({dir, file, name, kind, !off, locked});
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(mods.begin(), mods.end(), [](const ModFile& a, const ModFile& b) { return lower(a.name) < lower(b.name); });
    return mods;
}

bool setEnabled(ModFile& mod, bool on, std::wstring* err) {
    if (mod.enabled == on) return true;
    if (mod.locked) {
        if (err) *err = L"locked";
        return false;
    }
    std::wstring target = on ? mod.name : mod.name + L".off";
    std::wstring to = mod.dir + L"\\" + target;
    if (GetFileAttributesW(to.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (err) *err = target + L" is already there";
        return false;
    }
    if (!MoveFileExW(mod.path().c_str(), to.c_str(), 0)) {
        if (err) *err = L"Windows error " + std::to_wstring(GetLastError());
        return false;
    }
    mod.file = target;
    mod.enabled = on;
    return true;
}

std::vector<ModFile> scanMods(const std::wstring& home, const std::wstring& modsDir, const std::wstring& hostFile,
                              const std::wstring& selfFile) {
    std::vector<ModFile> mods;
    for (ModFile& m : scanFolder(home, hostFile, selfFile))
        if (m.kind == ModKind::HookPlugin) mods.push_back(std::move(m));
    for (ModFile& m : scanFolder(modsDir, hostFile, selfFile))
        if (m.kind == ModKind::LayerDll) mods.push_back(std::move(m));
    std::sort(mods.begin(), mods.end(), [](const ModFile& a, const ModFile& b) { return lower(a.name) < lower(b.name); });
    return mods;
}

std::wstring manifestPath(const ModFile& mod, const std::wstring& home) {
    for (const std::wstring& dir : {home, mod.dir}) {
        std::wstring p = dir + L"\\" + mod.stem() + L".luz.json";
        if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    return {};
}

}  // namespace luz
