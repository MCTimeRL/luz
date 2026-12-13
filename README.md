<p align="center"><img src="docs/brand/hero-luz.png" alt="Luz" width="100%"></p>

<p align="center"><a href="https://acuteflower.github.io/luz/index.html">Website</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzmenu.html">LuzMenu</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzhook.html">LuzHook</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luzlink">LuzLink</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luz/releases">Download</a> &nbsp;·&nbsp; <a href="README.de.md">Deutsch</a></p>

# Luz · GTA VI mod manager and LuzHook SDK

Install once, then use **F3** to manage plugins or **F2** for the driving HUD. Adding a second player? Get **LuzLink** on both PCs and open **F4** in story mode.

**[↓ Windows x64 · 1.0.0-rc.2](https://github.com/acuteflower/luz/releases/tag/v1.0.0-rc.2)** · [LuzLink · Co-op](https://acuteflower.github.io/luz/luzlink.html) · [LuzHook SDK ↓](https://github.com/acuteflower/luz/releases/download/v1.0.0-rc.2/LuzHook-v1.0.0-rc.2-sdk.zip) · [C++ Plugins](docs/plugins.md) · [Collaborate](https://github.com/acuteflower/luz/issues/new?template=collaboration.md)

> VODKA · GTA VI 1.0.2.1 · Story mode only. Back up your saves before testing.

<!-- community:start -->
## Collaborate with us

We welcome other mod teams, launcher authors, translators and players. Tell us what you are building and where the Luz family could help.

- **Plugin authors** — Show us the smallest plugin that demonstrates the SDK feature you need. A short example helps us design an API that works for other mods too.
- **Launcher teams** — Tell us your supported runner, folder layout and update flow. We can work through version checks, shared dependencies and clean removal together.
- **Players and creators** — Send us a guide, a translation or an in-game screenshot with your resolution, language and preferred credit. Controller and ultrawide examples are particularly useful.

[Propose a collaboration](https://github.com/acuteflower/luz/issues/new?template=collaboration.md) · [Contributing](https://github.com/acuteflower/luz/blob/main/CONTRIBUTING.md) · [Screenshot guide](https://github.com/acuteflower/luz/blob/main/docs/brand/ingame/README.md)

<!-- community:end -->


## Look inside

<table><tr><td width="20%" valign="top"><a href="docs/brand/en-mods.jpg"><img src="docs/brand/en-mods.jpg" alt="Luz · your mods"></a><br><sub><b>Luz · your mods</b><br>Every mod on and off with F3, favourites on top, key conflicts marked.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-player.jpg"><img src="docs/brand/en-player.jpg" alt="LuzMenu · player"></a><br><sub><b>LuzMenu · player</b><br>Health, stamina, running, jumping, wanted level: sliders with the game&#x27;s value beside yours.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-hud.jpg"><img src="docs/brand/en-hud.jpg" alt="LuzMenu · HUD"></a><br><sub><b>LuzMenu · HUD</b><br>Speedometer, coordinates, frame rate, chase timer and pinned values, each on its own.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-safe.jpg"><img src="docs/brand/en-safe.jpg" alt="Safe start"></a><br><sub><b>Safe start</b><br>After a crash Luz shows what changed last and undoes it with one key.</sub></td><td width="20%" valign="top"><a href="docs/brand/en-look.jpg"><img src="docs/brand/en-look.jpg" alt="One look"></a><br><sub><b>One look</b><br>Five skies that follow the game clock; glass, blur, neon and motion for both menus.</sub></td></tr></table>

<sub>Previews: the real menus, drawn by their own renderer over in-game screenshots.</sub>

<p align="center"><img src="docs/brand/installer-en.png" alt="Luz Installer" width="88%"><br><sub>Luz Installer & Updater: automatic VODKA detection, dependency graph, SHA-256 verification and live hot-reload.</sub></p>

<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD" width="100%"><br><sub>Real in-game screenshot: the HUD's speedometer and frame rate while driving.</sub></p>

## The Luz family

| | | | |
|---|---|---|---|
| **[Luz](https://acuteflower.github.io/luz/index.html)** · <kbd>F3</kbd><br>Mod manager | **[LuzMenu](https://acuteflower.github.io/luz/luzmenu.html)** · <kbd>F2</kbd><br>Trainer and HUD | **[LuzHook](https://acuteflower.github.io/luz/luzhook.html)** · <kbd>Insert</kbd><br>Runtime and SDK | **[LuzLink](https://github.com/acuteflower/luzlink)** · <kbd>F4</kbd><br>Two-player co-op |
| *Your mods, one key away.*<br>• Every LuzHook plugin and layer mod on and off<br>• Favourites, profiles (F7 switches), key conflicts<br>• Each mod's settings from its manifest<br>• Safe start after a crash, with undo | *Set up your character and your drive.*<br>• Health, stamina, regeneration, invincibility<br>• Running speed, jump height, gliding, swimming<br>• Wanted level, cash, who ignores you<br>• A HUD: speedometer, coordinates, FPS, chase timer, pins | *The hook that runs them.*<br>• Finds the game under any layer and binds its 6,829 named natives<br>• Loads and hot-reloads plugins (Insert & Installer IPC)<br>• Crash reports and save-game backups<br>• A C++ SDK, mouse native console and in-game tests | *Jason and Lucia, together.*<br>• Peer-to-peer story co-op over an encrypted UDP channel (Protocol 5)<br>• Roles, character swap, shared vehicles/entities, vitals & outfits<br>• Built-in F4 Luz card, diagnostics & offline ghost mode<br>• Install & update directly via Luz Installer |

## Download

Every [release](https://github.com/acuteflower/luz/releases) has:

| | |
|---|---|
| `LuzInstaller-v1.0.0-rc.2-win64.exe` | **Recommended:** Native Luz Installer & Updater for VODKA. Auto-detects paths, resolves dependencies, updates LuzHook, Luz, LuzMenu & [LuzLink](https://github.com/acuteflower/luzlink), with live in-game hot-reload. |
| `Luz-v1.0.0-rc.2-windows-x64.zip` | Manual all-in-one ZIP: LuzHook, Luz, LuzMenu, their manifests, SDK and `install.ps1`. |
| `LuzHook-v1.0.0-rc.2-sdk.zip` | For writing plugins: LuzHook.dll, the SDK headers and import library, an example manifest. |

## Install

1. **Run Luz Installer (VODKA)** · Download **`LuzInstaller-v1.0.0-rc.2-win64.exe`** from [Releases](https://github.com/acuteflower/luz/releases) and launch it. It installs itself to `%LOCALAPPDATA%\Luz\`, automatically detects your VODKA runner & GTA VI game folder, creates `mods\` if needed, and moves conflicting ViceHook files aside safely.
2. **Pick components** · LuzHook is installed automatically as the required base; Luz and LuzMenu are pre-selected, and **[LuzLink](https://github.com/acuteflower/luzlink)** co-op can be enabled with one click. Click **Install** — every archive is SHA-256 verified.
3. **Play & stay updated** · Start story mode: **F3** for Luz, **F2** for LuzMenu, **F4** for LuzLink. When a newer version ships, Luz notifies you in game; clicking **Update now** opens Luz Installer, updates plugins live via **hot-reload**, and returns focus straight to the game (or cleanly restarts VODKA on LuzHook updates).
4. **Manual ZIP (other layers)** · For VIctory, darner or larp, unpack `Luz-v1.0.0-rc.2-windows-x64.zip` and run `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<layer>\mods"`.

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
| <kbd>F3</kbd> | Luz: open and close the mod manager & Updates tab |
| <kbd>F2</kbd> | LuzMenu: open and close the trainer |
| <kbd>F4</kbd> | LuzLink: open and close the co-op card (optional) |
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
- **Transparent update check** · On start, Luz reads `catalog.json` once (read-only HTTPS, zero telemetry, no account) to notify you about updates. You can turn it off anytime in `Luz → Settings → Updates`.

## For modders

- **Show up in Luz** · Put a `<Plugin>.luz.json` beside your plugin: name, author, version, keys and settings. Luz lists it, marks key clashes and edits its settings. [Example](https://github.com/acuteflower/luz/blob/main/examples/NightCruise.luz.json) · [schema](https://github.com/acuteflower/luz/blob/main/luz/manifests/luz.schema.json)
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