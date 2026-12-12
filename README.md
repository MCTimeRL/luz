<p align="center"><img src="docs/brand/hero-luz.png" alt="Luz" width="100%"></p>

<p align="center"><a href="https://acuteflower.github.io/luz/index.html">Website</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzmenu.html">LuzMenu</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzhook.html">LuzHook</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luz/releases">Download</a> &nbsp;·&nbsp; <a href="README.de.md">Deutsch</a></p>

# Light for your story mode.

Luz is a mod manager, a trainer with a driving HUD, and the hook that runs them, in one download. Everything opens inside the game, in one look: F3 for your mods, F2 for your character and your drive. *Luz* is Spanish for light.

> **1.0.0 · in testing** &nbsp; The first release is being tested in game. Feedback is welcome. Offline story mode only. Nothing here touches online play.

## Look inside

<table><tr><td width="20%" valign="top"><a href="docs/brand/en-mods.jpg"><img src="docs/brand/en-mods.jpg" alt="Luz · your mods"></a><br><sub><b>Luz · your mods</b><br>Every mod on and off with F3, favourites on top, key conflicts marked.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-player.jpg"><img src="docs/brand/en-player.jpg" alt="LuzMenu · player"></a><br><sub><b>LuzMenu · player</b><br>Health, stamina, running, jumping, wanted level: sliders with the game&#x27;s value beside yours.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-hud.jpg"><img src="docs/brand/en-hud.jpg" alt="LuzMenu · HUD"></a><br><sub><b>LuzMenu · HUD</b><br>Speedometer, coordinates, frame rate, chase timer and pinned values, each on its own.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-safe.jpg"><img src="docs/brand/en-safe.jpg" alt="Safe start"></a><br><sub><b>Safe start</b><br>After a crash Luz shows what changed last and undoes it with one key.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-look.jpg"><img src="docs/brand/en-look.jpg" alt="One look"></a><br><sub><b>One look</b><br>Five skies that follow the game clock; glass, blur, neon and motion for both menus.</sub></td></tr></table>

<sub>Previews: the real menus, drawn by their own renderer over in-game screenshots.</sub>

<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD" width="100%"><br><sub>Real in-game screenshot: the HUD's speedometer and frame rate while driving.</sub></p>

## The Luz family

| | | |
|---|---|---|
| **[Luz](https://acuteflower.github.io/luz/index.html)** · <kbd>F3</kbd><br>Mod manager | **[LuzMenu](https://acuteflower.github.io/luz/luzmenu.html)** · <kbd>F2</kbd><br>Trainer and HUD | **[LuzHook](https://acuteflower.github.io/luz/luzhook.html)** · <kbd>Insert</kbd><br>Runtime and SDK |
| *Your mods, one key away.*<br>• Every LuzHook plugin and layer mod on and off<br>• Favourites, profiles (F7 switches), key conflicts<br>• Each mod's settings from its manifest<br>• Safe start after a crash, with undo | *Set up your character and your drive.*<br>• Health, stamina, regeneration, invincibility<br>• Running speed, jump height, gliding, swimming<br>• Wanted level, cash, who ignores you<br>• A HUD: speedometer, coordinates, FPS, chase timer, pins | *The hook that runs them.*<br>• Finds the game under any layer and binds its 6,800 natives<br>• Loads and reloads plugins (Insert)<br>• Crash reports and save-game backups<br>• A C++ SDK, a native console and in-game tests |

## Download

Every [release](https://github.com/acuteflower/luz/releases) has:

| | |
|---|---|
| `Luz-v1.0.0-windows-x64.zip` | Everything: LuzHook, Luz, LuzMenu, their manifests and `install.ps1`. **Take this one.** |
| `LuzHook-v1.0.0-sdk.zip` | For writing plugins: LuzHook.dll, the SDK headers and import library, an example manifest. |
| `Luz.asi · LuzMenu.asi` | One part alone, to update it in `mods\Luz`. Only with LuzHook of the same version. |

## Install

1. **You need** · GTA VI for PC running under a layer (VIctory, darner, larp or VODKA), in story mode. Nothing else: no other script hook. ViceHook must leave the mods folder, the installer moves it aside for you.
2. **Download** · The newest `Luz-v1.0.0-windows-x64.zip` from [Releases](https://github.com/acuteflower/luz/releases). It holds `mods\` (LuzHook.dll and the folder Luz with Luz and LuzMenu), the SDK and `install.ps1`.
3. **Install** · Close the game. Unpack the zip, then in that folder run `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<your layer>\mods"` (the table below has the folders). Without `-Mods` it finds the usual folders itself. Anything it replaces moves to `mods\_before-luzhook-<time>`.
4. **Play** · Start the game. A welcome card says Luz is there: F3 for Luz, F2 for LuzMenu. `mods\Luz\LuzHook.log` tells what LuzHook found if something is missing.

| Layer | Mods folder |
|---|---|
| VIctory and forks (foxhound …) | `%LOCALAPPDATA%\victory\mods` |
| darner | `%DARNER_HOME%\mods  or  %LOCALAPPDATA%\darner\mods` |
| larp | `<larp.exe folder>\mods  or  %LOCALAPPDATA%\larp\mods` |
| VODKA | `<vodka.exe folder>\mods  (or LARP_MODS_DIR)` |

```
mods\
  LuzHook.dll
  Luz\
    Luz.asi  LuzMenu.asi  *.luz.json  LuzHook.log
    settings\  crash\  saves\
```

## Keys

| | |
|---|---|
| <kbd>F3</kbd> | Luz: open and close the mod manager |
| <kbd>F2</kbd> | LuzMenu: open and close the trainer |
| <kbd>F7</kbd> | Luz: the next profile, from anywhere |
| <kbd>Insert</kbd> | LuzHook: reload every plugin |
| <kbd>7 / 9</kbd> | In a menu: the tab before / after (number pad) |
| <kbd>8 / 2</kbd> | In a menu: up / down |
| <kbd>4 / 6</kbd> | Change the selected value (held: faster) |
| <kbd>5</kbd> | Switch, or pin a live value |
| <kbd>Del</kbd> | Back to the game's value |
| <kbd>`</kbd> | LuzHook's native console (dev mode only) |

## LuzMenu

The trainer and HUD, F2. [More on its page](https://acuteflower.github.io/luz/luzmenu.html).

- **Condition** · Health and its maximum (50 to 500 %), healing by itself (x0 to x20), stamina and how fast it drains, fill up, clean up (blood, dirt, wetness).
- **Protection** · Invincible, falling over or not.
- **Movement** · Running speed x0.5 to x5, jump height x1 to x10, gliding when falling, swimming speed x1 to x5.
- **Wanted** · Wanted level, the highest it can go, how fast you are wanted, who ignores you, how visible you are.
- **Money** · Your cash, +$250,000.
- **HUD** · Speedometer (dial or digits, km/h or mph, trip), health and stamina, coordinates and heading, frame rate with history, chase timer, pinned values. All six start off; position and size are yours.

## Play safe

- **Safe start** · If the game ended in a crash, Luz opens on its own and lists the changes made just before. One key undoes them.
- **Crash reports** · A crash leaves `mods\Luz\crash\<time>\report.txt`: where it crashed, which plugin ran, the last natives it called, and a minidump. Luz shows it at the next start.
- **Save backups** · Your saves (about 1 MB) are copied to `mods\Luz\saves` when the game starts and before story jumps; the last 20 are kept. One goes back at the next start, and the replaced saves are kept too.
- **Offline only** · LuzHook does nothing online and sends nothing anywhere. No account, no telemetry, no updater.

## For modders

- **Show up in Luz** · Put a `<Plugin>.luz.json` beside your plugin: name, author, version, keys and settings. Luz lists it, marks key clashes and edits its settings. [Example](examples/NightCruise.luz.json) · [schema](https://github.com/acuteflower/luz/blob/main/luz/manifests/luz.schema.json)
- **Write a plugin** · An `.asi` in `mods\Luz` with the C++ SDK: Script Hook V's shape, GTA VI's natives. [Plugin guide](https://github.com/acuteflower/luz/blob/main/docs/plugins.md) · [SDK headers](https://github.com/acuteflower/luz/tree/main/sdk/inc)
- **Find what natives do** · Dev mode adds a console (call any native), a call tracer, before/after snapshots and scripted in-game tests. [Dev mode](https://github.com/acuteflower/luz/blob/main/docs/dev-mode.md)

## Building

Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
cmake --install build --prefix stage --config Release
```

`tools\test.ps1` runs every check that needs no game. `tools\package.ps1` makes the release downloads in `dist\`.

**Documentation:** [Plugins and SDK](docs/plugins.md) · [Dev mode](docs/dev-mode.md) · [Crash reports, save backups](docs/safety.md) · [Layers](docs/layers.md) · [Inside Luz and LuzMenu](luz/README.md) · [Examples](examples/README.md) · [Changelog](CHANGELOG.md)

## Questions

<details><summary><b>Does it work online?</b></summary>

No, and it never will. LuzHook stays in offline story mode.

</details>
<details><summary><b>Do I need ViceHook or Script Hook?</b></summary>

No. LuzHook replaces ViceHook (it started as a fork of it). The two can't run together; the installer moves ViceHook aside.

</details>
<details><summary><b>Which game build?</b></summary>

Xbox Series 1.0.2.1 (build 1794606036) under a PC layer. Other builds: LuzHook binds natives by id and says in its log what it found.

</details>
<details><summary><b>Where are my settings?</b></summary>

`mods\Luz\settings`: LuzHook.ini, Luz.ini, LuzMenu.ini, profiles. Copy the folder to keep them.

</details>
<details><summary><b>How do I remove it?</b></summary>

Delete `mods\LuzHook.dll` and the folder `mods\Luz`. The game itself is never changed.

</details>
<details><summary><b>Controller?</b></summary>

Yes: Xbox pads, and PlayStation pads where the layer reads them through SDL (VODKA, larp).

</details>
<details><summary><b>Something broke. What do I send?</b></summary>

[Open an issue](https://github.com/acuteflower/luz/issues/new/choose) with the steps and `report.txt` from `mods\Luz\crash` if there is one. No saves, no game files.

</details>

## Contribute

Pull requests welcome: [guide](CONTRIBUTING.md) · [Report a problem](https://github.com/acuteflower/luz/issues/new/choose).

## Credits

LuzHook started as a fork of [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich (MIT). Native names and types from ScriptHook VI's / modpapi's NativeDB (CC BY 4.0). MinHook by Tsuda Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).

---

<sub>[MIT](LICENSE) · Independent fan project for offline story mode. Not affiliated with Rockstar Games or Take-Two Interactive. Screenshots show the game; the menus, logo and code are the project's own.</sub>
