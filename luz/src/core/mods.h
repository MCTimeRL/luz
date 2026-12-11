// Luz's view of a mods folder: which files are mods, of which kind, and whether they are on.
//
// A mod is switched off by renaming it: "x.asi" -> "x.asi.off", "x.dll" -> "x.dll.off". Hooks and layers load only
// files that end in .asi / .dll, so the renamed file is left alone and nothing else about it changes.
//
// Two folders: the layer's mods\ (LuzHook.dll and the layer DLLs, loaded by the layer before the game starts) and
// mods\Luz\ (the plugins LuzHook loads and reloads, their .luz.json manifests, settings\).
#pragma once
#include <string>
#include <vector>

namespace luz {

enum class ModKind {
    HookPlugin,  // .asi in mods\Luz: loaded by LuzHook, which can unload and load it again in game
    LayerDll,    // .dll: loaded by the layer (larp, VODKA, VIctory) before the game starts; a change waits for a restart
};

struct ModFile {
    std::wstring dir;   // the folder it is in
    std::wstring file;  // its file name as it is now, ".off" included
    std::wstring name;  // its file name when on ("LuzMenu.asi")
    ModKind kind;
    bool enabled;       // the file name ends in .asi / .dll
    bool locked;        // the hook itself or Luz: never switched off from here

    std::wstring path() const { return dir + L"\\" + file; }
    std::wstring stem() const;  // "LuzMenu"
};

// The mods in DIR, sorted by name. HOST_FILE (the hook, "LuzHook.dll") and SELF_FILE ("Luz.asi") are listed as
// locked. Files that are no mod (.ini, .log, ...) are left out.
std::vector<ModFile> scanFolder(const std::wstring& dir, const std::wstring& hostFile, const std::wstring& selfFile);

// Renames the mod to switch it on or off. False, with ERR set, when it is locked, when a file of the target name is
// already there, or when Windows refused the rename.
bool setEnabled(ModFile& mod, bool on, std::wstring* err);

// Every mod Luz shows: the plugins (.asi) in HOME (mods\Luz) and the layer DLLs (.dll, the host among them) in
// MODS_DIR (mods), sorted by name. A .dll in HOME or an .asi in MODS_DIR is no mod of the Luz family: left out.
std::vector<ModFile> scanMods(const std::wstring& home, const std::wstring& modsDir, const std::wstring& hostFile,
                              const std::wstring& selfFile);

// A mod's ".luz.json" manifest ("LuzMenu.luz.json"): in HOME (mods\Luz) for every mod, else beside the mod; "" when
// there is none.
std::wstring manifestPath(const ModFile& mod, const std::wstring& home);

}  // namespace luz
