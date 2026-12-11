// Luz's view of a mods folder: which files are mods, of which kind, and whether they are on.
//
// A mod is switched off by renaming it: "x.asi" -> "x.asi.off", "x.dll" -> "x.dll.off". Hooks and layers load only
// files that end in .asi / .dll, so the renamed file is left alone and nothing else about it changes.
#pragma once
#include <string>
#include <vector>

namespace luz {

enum class ModKind {
    HookPlugin,  // .asi: loaded by the script hook (ViceHook), which can unload and load it again in game
    LayerDll,    // .dll: loaded by the layer (larp, VODKA, VIctory) before the game starts; a change waits for a restart
};

struct ModFile {
    std::wstring dir;   // the folder it is in
    std::wstring file;  // its file name as it is now, ".off" included
    std::wstring name;  // its file name when on ("ViceMenu.asi")
    ModKind kind;
    bool enabled;       // the file name ends in .asi / .dll
    bool locked;        // the hook itself or Luz: never switched off from here

    std::wstring path() const { return dir + L"\\" + file; }
    std::wstring stem() const;  // "ViceMenu"
};

// The mods in DIR, sorted by name. HOST_FILE (the hook, "ViceHook.dll") and SELF_FILE ("Luz.asi") are listed as
// locked. Files that are no mod (.ini, .log, ...) are left out.
std::vector<ModFile> scanFolder(const std::wstring& dir, const std::wstring& hostFile, const std::wstring& selfFile);

// Renames the mod to switch it on or off. False, with ERR set, when it is locked, when a file of the target name is
// already there, or when Windows refused the rename.
bool setEnabled(ModFile& mod, bool on, std::wstring* err);

// The ".luz.json" manifest beside a mod ("ViceMenu.luz.json"), or "" when there is none.
std::wstring manifestPath(const ModFile& mod);

}  // namespace luz
