# Layers: where LuzHook runs

GTA VI runs on PC through a layer (VIctory and its forks, darner, larp, VODKA). The layer loads the files in its
`mods` folder before the game starts. LuzHook goes there; the Luz family's plugins go into `Luz\` inside it:

```
<layer>\mods\
  LuzHook.dll            the hook (the layer loads it)
  worldsmith.dll ...     other layer mods (Luz lists them; a change applies at the next start)
  Luz\
    Luz.asi              mod manager, F3
    LuzMenu.asi          trainer, F2
    *.asi                any other LuzHook plugin
    *.luz.json           manifests: what Luz shows for each mod and its settings
    LuzHook.log
    settings\            LuzHook.ini, Luz.ini, LuzMenu.ini, profiles.txt, session.txt
    dev\                 dev mode only: LuzConsole.log, LuzTrace.log, LuzConsole.run
```

The layer only loads what is in `mods` itself, never `mods\Luz`, so every plugin loads once, from LuzHook, and
LuzHook can unload and reload it (Insert, or Luz). LuzHook finds the game by its own debug record
(`game_scarlett_master.pdb`), whatever the layer names the module; `LuzHook.log` says which module it found.

| Layer | Mods folder | Tested with ViceHook (LuzHook's base) |
|---|---|---|
| VIctory, VIctory-NVIDIA | `%LOCALAPPDATA%\victory\mods` | yes |
| foxhound and other VIctory forks | `%LOCALAPPDATA%\victory\mods` | no |
| darner | `%DARNER_HOME%\mods`, else `%LOCALAPPDATA%\darner\mods` | no |
| [larp](https://git.larpcity.xyz/larpcity/larp) | `<larp folder>\mods`, `<larp.exe folder>\mods` or `%LOCALAPPDATA%\larp\mods` | yes |
| [VODKA](https://github.com/skuza-oss/vodka) (a fork of larp) | `<vodka.exe folder>\mods`, or the folder in `LARP_MODS_DIR` | yes |

LuzHook 0.1 itself is tested under VODKA first ([workflow.md](workflow.md): every change is run in game before a
release).

## Pads

LuzHook reads the keyboard and pads the way the layer feeds them to the game: `GetAsyncKeyState` and XInput (Xbox
pads, and whatever DS4Windows or Steam shows as one), and, where the layer reads controllers through SDL 3 (larp
builds that ship `bin\SDL3.dll`, VODKA), the pads SDL sees, PlayStation pads included. Plugins get all of them
merged (`getPadState`), and `blockGameInput` keeps the d-pad, A and B from the game while a menu is open.

Under darner, the **Gamepad** input mode's Sony fallback and **DualSense (Native)** read the controller directly,
not through XInput: plugins don't see that controller there. The keyboard works. darner uses F1 for its own menu.

## ViceHook in the same mods folder

ViceHook and LuzHook would both hook the game's script tick and input. When `ViceHook.dll` is loaded too, LuzHook
stays off and `LuzHook.log` says so: take `ViceHook.dll` and its `.asi` plugins out of the mods folder.
