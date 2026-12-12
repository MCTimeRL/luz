<p align="center"><img src="docs/brand/hero.png" alt="Luz" width="100%"></p>

<p align="center">[Luz](https://github.com/acuteflower/luz) · [LuzMenu](https://github.com/acuteflower/luzmenu) · **LuzHook** &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luzhook/">Website</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luz/releases">Download</a> &nbsp;·&nbsp; <a href="README.de.md">Deutsch</a></p>

# The hook under the Luz family.

LuzHook finds GTA VI under any PC layer, binds its natives and runs plugins on the game's script thread. This repository is the source of all three parts: LuzHook, Luz and LuzMenu, with the SDK, tests and tools.

> **1.0.0 · in testing** &nbsp; The first release is being tested in game. Feedback is welcome. Offline story mode only. Nothing here touches online play.

> Part of [Luz](https://github.com/acuteflower/luz): get the whole package there, LuzHook, Luz and LuzMenu in one download.

## Look inside

<table><tr><td width="33%" valign="top"><a href="docs/brand/en-history.jpg"><img src="docs/brand/en-history.jpg" alt="One history"></a><br><sub><b>One history</b><br>LuzHook, Luz and LuzMenu share their notifications: the last 32 in F3.</sub></td><td width="33%" valign="top"><a href="docs/brand/en-keys.jpg"><img src="docs/brand/en-keys.jpg" alt="Manifests"></a><br><sub><b>Manifests</b><br>A .luz.json beside a plugin tells Luz its keys and settings.</sub></td><td width="33%" valign="top"><a href="docs/brand/en-profiles.jpg"><img src="docs/brand/en-profiles.jpg" alt="Profiles and reload"></a><br><sub><b>Profiles and reload</b><br>Insert reloads every plugin without restarting the game.</sub></td></tr></table>

<sub>Previews: the real menus, drawn by their own renderer over in-game screenshots.</sub>

<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD in game" width="100%"><br><sub>Real in-game screenshot: the HUD's speedometer and frame rate while driving.</sub></p>

## What LuzHook does

- **For players** · Nothing to do: LuzHook comes with [Luz](https://github.com/acuteflower/luz), installs with it and runs the plugins. Insert reloads them, `mods\Luz\LuzHook.log` says what it found.
- **Under the hood** · Finds the game by its debug record under VIctory, darner, larp or VODKA; binds 6,829 natives by id (names from a NativeDB, 207 more since 1.0); runs plugin scripts as fibers on the game's script thread; keyboard and pads; an overlay the plugins draw on.
- **Safety** · Crash reports with the running plugin and its last natives; save-game backups with undo; a native that faults three times in a row is not called again.
- **Dev mode** · `dev=1` in `settings\LuzHook.ini`: a console (the key left of 1) that calls any native, a call tracer, `snap` / `diff` before and after, and in-game tests (`test`, `expect`, `press`) run from a file.

## Building

Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
cmake --install build --prefix stage --config Release
```

`tools\test.ps1` builds everything and runs the self-tests and renderer tests. Install into a layer: `install.ps1 -Mods "<layer>\mods"`.

## Documentation

[Plugins / SDK](docs/plugins.md) · [Dev mode](docs/dev-mode.md) · [Crash reports, saves](docs/safety.md) · [Layers](docs/layers.md) · [Luz and LuzMenu inside](luz/README.md) · [Native research](docs/forschungsagent.md) · [Changelog](CHANGELOG.md)

## Credits

LuzHook started as a fork of [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich (MIT). Native names and types from ScriptHook VI's / modpapi's NativeDB (CC BY 4.0). MinHook by Tsuda Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).

## Contribute

Pull requests welcome: [guide](CONTRIBUTING.md) · [Report a problem](https://github.com/acuteflower/luzhook/issues/new/choose). Code lives in [LuzHook](https://github.com/acuteflower/luzhook), where all three parts are built.

---

<sub>[MIT](LICENSE) · [Third-party notices](https://github.com/acuteflower/luzhook/blob/main/NOTICE.md) · Independent fan project for offline story mode. Not affiliated with Rockstar Games or Take-Two Interactive. Screenshots show the game; the menus, logo and code are the project's own.</sub>
