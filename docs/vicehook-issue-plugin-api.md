**Title:** Proposal: exports to list, load and unload single plugins (for an in-game mod manager)

---

Hi, thanks for ViceHook. I'm building **Luz**, an in-game mod manager that runs as a ViceHook plugin (`Luz.asi`): F3 opens a list of the mods in the mods folder, switches them on and off, and shows their settings from a small JSON manifest beside each mod. Before I build on ViceHook for the "switch on and off while the game runs" part, I'd like to ask whether you'd take exports for it, and in which shape.

**What's there today.** `reloadPlugins()` in `src/core.cpp` already does the hard part for all plugins at once: it marks their scripts dead, drops their keyboard handlers, `FreeLibrary`s them on the tick thread after the scripts ran, and loads them again from fresh copies. A plugin can't reach it: only Insert starts it, and it can't name one plugin.

**What Luz does without it.** Rename `x.asi` to `x.asi.off` (the loader only takes `*.asi`) and ask the user to press Insert. That works, but it reloads every plugin, Luz included, and loses their state.

**Proposal.** Four exports, following CONTRIBUTING (thread and version in `main.h`; looked up with `GetProcAddress`, so plugins still run under 0.6.0):

```c
// ---- Plugins (since 0.7.0) -------------------------------------------------
// The .asi plugins ViceHook knows: those loaded, and those it found but could not load.
typedef struct VhPluginInfo {
    char file[260];   // "ViceMenu.asi", as in the mods folder (UTF-8)
    BOOL loaded;
    DWORD error;      // the Windows error when it did not load, else 0
} VhPluginInfo;
VH_API int  pluginCount(void);                      // any thread
VH_API BOOL pluginInfo(int index, VhPluginInfo* out); // any thread; FALSE past the end

// Unloads one plugin, or loads one .asi from the mods folder (from a fresh copy, as the reload does). Both are
// queued and run on the tick thread after the scripts ran, as reloadPlugins() does; the result is in ViceHook.log
// and in pluginInfo afterwards. FALSE when the file isn't there or it is the calling plugin itself.
VH_API BOOL pluginUnload(const char* file);         // any thread
VH_API BOOL pluginLoad(const char* file);           // any thread

// Insert's reload of every plugin, from a plugin (Luz's "reload all").
VH_API void pluginsReload(void);                    // any thread
```

**Implementation sketch.** `reloadPlugins()`'s per-plugin cleanup becomes `unloadPlugin(Plugin&)`; `loadPlugins()`'s per-file part becomes `loadPlugin(path)`; a small queue (like `g_reload`) carries the requests to the tick thread. The `Plugin` struct keeps its file name. I'd write it, with a `reloadtest` case for single load and unload, and the README part.

**Open questions for you.**
1. Is this a direction you want in ViceHook, or would you rather keep plugin management out of it?
2. Names and shape: anything you'd change (one `pluginSetLoaded(file, BOOL)` instead of two)?
3. Should a plugin be able to unload itself? I'd refuse it (its own code would be running), as above.

Luz itself is a separate project (MIT): it works without these exports and uses them where they exist.
