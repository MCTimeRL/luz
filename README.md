# LuzHook: the Luz family for GTA VI story mode

LuzHook is a script hook for GTA VI story mode on PC (under VIctory, darner, larp or VODKA), with its own plugins: Luz,
the in-game mod manager, and LuzMenu, the trainer. One look, one folder, one build. Offline story mode only.

| Part | File | What |
|---|---|---|
| **LuzHook** | `mods\LuzHook.dll` | finds the game, binds its natives, runs plugin scripts on the game's script thread, loads and reloads the plugins in `mods\Luz` |
| **Luz** | `mods\Luz\Luz.asi` | **F3**: your mods, on and off, their settings, profiles, key conflicts, a safe start after a crash |
| **LuzMenu** | `mods\Luz\LuzMenu.asi` | **F2**: the trainer, tab by tab (Player first) |

LuzHook started as a fork of [ViceHook](https://github.com/0x000NULL/vicehook) 0.9.0 by Ethan Aldrich (MIT): its
loader, native binding, input, overlay, spawning and research tools, and nothing else. Its Lua mods, ViceMenu and its
release tooling are not part of LuzHook; LuzMenu takes ViceMenu's place.

## Install

Close the game, then from the release zip (or the repo, after a build):

```
powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<layer>\mods"
```

That puts `LuzHook.dll` into the mods folder and the plugins and manifests into `mods\Luz`. Anything it replaces
(ViceHook.dll and ViceMenu, which would keep LuzHook off; Luz and LuzMenu from before `mods\Luz`) moves into
`mods\_before-luzhook-<time>`, and their settings into `mods\Luz\settings`. Where each layer's mods folder is, and how
the folder is laid out: [docs/layers.md](docs/layers.md).

In game: **F3** Luz, **F2** LuzMenu, **Insert** reloads the plugins. `mods\Luz\LuzHook.log` says what LuzHook found.

## Keys

| Key | |
|---|---|
| F3 | Luz: open and close |
| F2 | LuzMenu: open and close |
| F7 | Luz: the next profile, from anywhere |
| Insert | LuzHook: reload every plugin |
| \` | LuzHook's native console, in dev mode only |

In a card: Num 8 / 2 or arrows choose, Num 5 or Enter switches, Num 4 / 6 change a value, Num 7 / 9 switch tabs,
Num 0 or Backspace goes back. Pads: d-pad, A, B, LB / RB.

## Dev mode: finding new features

The native console and the native call tracer (from ViceHook) are off for players. Dev mode turns them on: in Luz,
LuzHook > Developer > Dev mode (or `dev=1` in `mods\Luz\settings\LuzHook.ini`), then restart the game.
[docs/dev-mode.md](docs/dev-mode.md) describes them; [docs/workflow.md](docs/workflow.md) is how a feature goes from
an idea through the console and the tracer into LuzMenu.

## Docs

| | |
|---|---|
| [docs/luzhook-konzept.md](docs/luzhook-konzept.md) | the plan: what LuzHook is, what it took from ViceHook, how we work on it (German) |
| [docs/workflow.md](docs/workflow.md) | finding a feature, building it, testing it, releasing it (German) |
| [luz/README.md](luz/README.md) | Luz and LuzMenu in detail |
| [luz/docs/luzmenu-konzept.md](luz/docs/luzmenu-konzept.md) | LuzMenu's design and its tabs (German) |
| [docs/plugins.md](docs/plugins.md) | writing a plugin: the SDK, the exports, how the game's script VM differs from GTA V's |
| [docs/layers.md](docs/layers.md) | the layers, the mods folder, pads |
| [docs/dev-mode.md](docs/dev-mode.md) | the console and the tracer |
| [docs/SPAWNING.md](docs/SPAWNING.md), [docs/MONEY-LOOKS-MOVEMENT.md](docs/MONEY-LOOKS-MOVEMENT.md), [docs/research](docs/research) | how the game does what LuzMenu uses (research, from ViceHook) |

## Building

Visual Studio 2022 (Desktop C++), CMake 3.21 or newer, Python 3:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
```

| Path | |
|---|---|
| `src/`, `sdk/inc/` | LuzHook and its SDK (`main.h`, `natives.h`, `nativecaller.h`, `types.h`) |
| `luz/` | Luz, LuzMenu and their libraries (luzcore, luzui) |
| `data/` | the NativeDB and LuzMenu's lists (vehicles, weapons, places, landmarks, story, tuning) |
| `tests/` | LuzHook's offline tests; `selftest.exe <game_scarlett_master.exe>` checks the natives and engine patterns against a game dump |
| `tools/` | `test.ps1` (every offline check, as CI runs them), `install.ps1`, the list and native table generators |

## Credits

- **ViceHook** by Ethan Aldrich and its contributors (MIT): LuzHook's base. Its research (spawning, money, looks,
  movement, the story flow, the engine patterns) is in `docs/`.
- **ScriptHook VI's NativeDB** (CC BY 4.0): the natives' names and types. See [NOTICE.md](NOTICE.md).
- **MinHook** by Tsuda Kageyu (BSD 2-Clause).

## Licence

MIT, see [LICENSE](LICENSE); third-party material in [NOTICE.md](NOTICE.md). GTA VI is a trademark of Take-Two
Interactive. Not affiliated with Rockstar Games, Take-Two, ViceHook, or any layer.
