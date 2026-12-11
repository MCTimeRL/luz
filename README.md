# Luz: an in-game mod manager for GTA VI

Luz is a mod manager that runs inside the game: **F3** opens a list of your mods, switches them on and off, and shows
their settings, without leaving the game. *Luz* is Spanish for light: a mod is a switch, on or off.

It runs as a plugin of [ViceHook](https://github.com/0x000NULL/vicehook) (the script hook for GTA VI story mode),
and is built so that other hooks can be added later. Offline story mode only.

> **Status: phase 4.** F3 opens Luz: the mods in the folder (ViceHook plugins and the layer's DLLs), each with its
> switch, and their settings from manifests, applied at once; profiles; key conflicts; a safe start after a crash; in
> English and German. See the roadmap.

![Luz: the mods and ViceMenu's settings, drawn by Luz's own renderer (tests/uishot.cpp)](docs/luz-ingame-render.png)

## The look

A card of night-blue glass on the right of the screen, with Luz's pink: the neon "luz" over it stutters on as it
opens, and a mod that is on has its colour lit. The chosen row is a band of white; settings are switches, choices
(‹ value 2 / 3 ›), sliders and key caps; under the list, what the chosen row is and when a change applies.

Three tabs: **Mods**, **Profiles** and **Luz** (its own settings: language, keys, apply at once, safe start).

| Key | Mods | Settings | Profiles |
|---|---|---|---|
| Num 8 / Num 2, ↑ ↓, d-pad | choose | choose | choose |
| Num 5, Enter, A | switch the mod on or off | switch, next choice, or bind a key | apply it, or save a new one |
| Num 6 / Num 4, → ←, d-pad | open its settings | change the value | |
| Num 7 / Num 9, PgUp PgDn, LB RB | tabs | tabs | tabs |
| Num ., Del, X | | | delete (press twice) |
| Num 0, Backspace, Esc, B | close | back to the mods | close |
| F3 (Luz tab) | open and close | open and close | open and close |
| F7 (Luz tab) | the next profile, from anywhere in the game, with Luz closed | | |

Luz draws this itself (Direct2D on a DirectComposition swap chain, in a click-through window over the game, on a
thread of its own), so it needs nothing from the hook's overlay.

## Install

1. Have ViceHook working in your layer's mods folder (VODKA: `<vodka.exe folder>\mods`; larp, VIctory: see
   ViceHook's README, "Other layers").
2. Copy `Luz.asi` into that same folder.
3. In game, press **F3**.

To uninstall, delete `Luz.asi`.

## How it works

Luz knows two kinds of mods in the folder:

| Kind | Files | Switched |
|---|---|---|
| Plugin | `.asi`, loaded by ViceHook | at once: Luz has ViceHook reload the plugins (Luz comes back where it was) |
| Layer DLL | `.dll`, loaded by the layer before the game starts | at the next start |

A mod is switched off by renaming it to `.off` (`ViceMenu.asi` -> `ViceMenu.asi.off`): hooks and layers only load
`.asi` and `.dll`, so nothing else about the mod changes, and switching it back on is renaming it back. `ViceHook.dll`
and `Luz.asi` are never switched off from Luz.

### Applying at once

A plugin switched on or off, or a setting with `"applies": "reload"`, is applied about a second after the last change:
Luz has ViceHook reload every plugin, through a `pluginsReload` export when ViceHook has one (proposed upstream,
[docs/vicehook-issue-plugin-api.md](docs/vicehook-issue-plugin-api.md)), else by pressing its reload key, Insert, for
it. Luz is reloaded too and opens again where it was. A mod that reads its settings file again by itself declares
`"applies": "live"` (ViceMenu does, from the build that watches `ViceMenu.ini`). Layer DLLs and `"restart"` settings
wait for the next game start, and Luz says so. "Apply at once" in the Luz tab turns the reloading off.

### Key conflicts

Luz knows every key in use: ViceHook's (Insert, \`), its own, and those in each manifest (key settings with their
current value, and fixed hotkeys). Two mods that are on with the same key are marked in the list, at the key in the
settings, and under it in the details.

### Profiles and safe start

A profile is which mods are on (`Luz\profiles.txt`, one line each: `Story=ViceMenu.asi,worldsmith.dll`). Every change
made in Luz is noted in `Luz\session.txt` until the game closes normally; after a game that did not (a crash, or
ended from outside), Luz opens at the next start and offers to undo those changes.

### Manifests

A mod can come with `<mod>.luz.json` beside it: its name, author, version, hotkeys, and the settings Luz shows for
it, each one bound to a key in the settings file the mod already reads (an INI file, or key=value lines), and
translations of its texts. A mod needs no code for it, and a manifest can be written for a mod by anyone. The format is
[manifests/luz.schema.json](manifests/luz.schema.json) (draft), with [ViceMenu](manifests/ViceMenu.luz.json) and
[worldsmith](manifests/worldsmith.luz.json) as examples.

## LuzMenu: the trainer

`LuzMenu.asi` is the Luz family's trainer, a plugin of its own beside Luz: **F2** opens the same card with the game's
features instead of mods. Only one card is open at a time; opening one closes the other. LuzMenu runs without Luz, and
beside ViceMenu.

- **Live status** at the top: who you play, health, wanted stars, cash.
- **Player** tab: Protection (Invincible, Heal, Stay on your feet, Invisible), Police (Never wanted, the wanted level as
  stars that act at once, Police ignore you, Everyone ignores you), Movement (Unlimited stamina, Run Off to x3, Super
  jump, Hold in place, Launch up), Money (cash, the game's +$250,000 cheat), Character (bring the other one), Reset.
  Under the list, what the chosen row does, with a preview (the stars, the run speed, the cash before and after); a
  pink dot marks what is on, an amber one a side effect.
- **Settings** tab: language, restore at start, the key.
- Settings and switches live in `LuzMenu\LuzMenu.ini`, read again when it changes, so Luz can show and change them
  ([manifests/LuzMenu.luz.json](manifests/LuzMenu.luz.json)).

It uses the natives ViceMenu uses (tested there under VIctory, larp and VODKA); LuzMenu itself has not been run in game
yet. Its script fiber is the only place that calls the game; the card only sets what it wants and reads a snapshot.
The plan and what is still open: [docs/luzmenu-konzept.md](docs/luzmenu-konzept.md).

## Roadmap

| Phase | What |
|---|---|
| 0 | Project, core (mods folder, on/off by rename), F3 list (read only), manifest draft, proposal to ViceHook |
| 1 | Switching mods on and off from the list |
| 2 | Settings from manifests, written to the mod's settings file; manifests for common mods |
| 3 | Applying at once (plugin reload); one plugin at a time once ViceHook has the exports for it (proposed upstream) |
| 4 | Profiles, key conflicts, a safe start after a crash, German; next: an SDK header for live settings |
| 5 | More hooks, releases |

## Building

Visual Studio 2022 (Desktop C++) and CMake 3.21 or newer:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\coretest.exe
build\Release\uishot.exe <background.png> build\shot
build\Release\menushot.exe <background.png> build\menu
```

`uishot` draws the screen with its real code, off screen, into PNGs: just opened, lit, and after switching a mod.
`menushot` does the same for LuzMenu over a made-up game, and checks what its keys do.

The card is `luzui` (`src/ui`: renderer, neon signs, style, `Kit`), shared by both plugins. `Luz.asi` and
`LuzMenu.asi` look ViceHook's exports up at run time, so building needs no ViceHook SDK; LuzMenu's natives come from
ViceHook's `natives.h` (`third_party/vicehook-sdk`).

## Licence

MIT, see [LICENSE](LICENSE). Not affiliated with Rockstar Games, Take-Two, ViceHook or any layer.
