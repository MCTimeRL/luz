# Luz and LuzMenu: the Luz family's plugins

Two LuzHook plugins in `mods\Luz`, on one look (luzui: a card of night-blue glass on the right of the screen, Luz's
pink, the neon "luz"). Only one card is open at a time; opening one closes the other. *Luz* is Spanish for light.

![Luz: the mods and their settings, drawn by Luz's own renderer (tests/uishot.cpp)](docs/luz-ingame-render.png)

## Luz: the mod manager (F3)

F3 opens a list of your mods: switch them on and off, and change their settings, without leaving the game.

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

### The mods it knows

| Kind | Where | Switched |
|---|---|---|
| Plugin | `.asi` in `mods\Luz`, loaded by LuzHook | at once: Luz has LuzHook reload the plugins (Luz comes back where it was) |
| Layer DLL | `.dll` in `mods`, loaded by the layer before the game starts | at the next start |
| LuzHook | `mods\LuzHook.dll` | always on; its settings (dev mode) are in its row |

A mod is switched off by renaming it to `.off` (`LuzMenu.asi` -> `LuzMenu.asi.off`): hooks and layers only load `.asi`
and `.dll`, so nothing else about the mod changes, and switching it back on is renaming it back.

### Applying at once

A plugin switched on or off, or a setting with `"applies": "reload"`, is applied about a second after the last change:
Luz asks LuzHook to reload every plugin (`pluginsReload`), and is reloaded too, opening again where it was. A mod that
reads its settings file again by itself declares `"applies": "live"` (LuzMenu does). Layer DLLs and `"restart"`
settings wait for the next game start, and Luz says so. "Apply at once" in the Luz tab turns the reloading off; Insert
then applies.

### Key conflicts

Luz knows every key in use: LuzHook's (Insert, and \` in dev mode), its own, and those in each manifest (key settings
with their current value, and fixed hotkeys). Two mods that are on with the same key are marked in the list, at the
key in the settings, and under it in the details.

### Profiles and safe start

A profile is which mods are on (`settings\profiles.txt`, one line each: `Story=LuzMenu.asi,worldsmith.dll`). Every
change made in Luz is noted in `settings\session.txt` until the game closes normally; after a game that did not (a
crash, or ended from outside), Luz opens at the next start and offers to undo those changes.

### Manifests

A mod can come with `<mod>.luz.json` in `mods\Luz`: its name, author, version, hotkeys, and the settings Luz shows for
it, each one bound to a key in the settings file the mod already reads (an INI file, or key=value lines), and
translations of its texts. A mod needs no code for it, and anyone can write a manifest for a mod. The format is
[manifests/luz.schema.json](manifests/luz.schema.json); [LuzHook](manifests/LuzHook.luz.json),
[LuzMenu](manifests/LuzMenu.luz.json) and [worldsmith](manifests/worldsmith.luz.json) are examples.

## LuzMenu: the trainer (F2)

The same card with the game's features instead of mods. It replaces ViceHook's ViceMenu, tab by tab
([docs/luzmenu-konzept.md](docs/luzmenu-konzept.md)).

- **Live status** at the top: who you play, health, wanted stars, cash.
- **Player** tab: Condition (health, stamina, the six vitals, fill up), Protection (Invincible, falling over),
  Movement (running speed x0.5 to x3, jump height x1 to x10), Being noticed (wanted level, highest wanted level, who
  ignores you, visibility 0 to 100 %), Money (cash, the game's +$250,000 cheat), Reset.
- **Every value is a slider**, not a few fixed steps: 4 and 6 move it, faster while held; digits type it (1,85); Del
  gives the game's own value back, and a fine tick on the slider shows where that is; 5 switches between the game's
  and yours.
- **Live values** (health, stamina, the wanted level, the vitals) show the game's as it changes, and **5 pins one**:
  LuzMenu holds it there. The wanted level pinned at no star is "never wanted"; pinned at three, the chase never ends.
- Under the list, what the chosen row does, with the game's value beside yours; a pink dot marks what is on or
  pinned, an amber one a side effect.
- **Settings** tab: language, restore at start (values and pins), the key.
- Settings and switches live in `settings\LuzMenu.ini`, read again when it changes, so Luz can show and change them.

It uses the natives ViceHook's ViceMenu used (tested there under VIctory, larp and VODKA). Its script fiber is the only
place that calls the game; the card only sets what it wants and reads a snapshot.

## Code

| Folder | What |
|---|---|
| `src/core` | luzcore: mods, manifests, settings files, profiles, safe start. No game, no window; `tests/coretest.cpp` |
| `src/ui` | luzui: the renderer (Direct2D on a DirectComposition swap chain, in a click-through window over the game, on a thread of its own), the neon, the card's kit; Luz's screen |
| `src/menu` | LuzMenu's card and its game side (`game.cpp`, on the script fiber) |
| `src/hosts` | LuzHook's exports, bound at run time |
| `src/plugin` | `Luz.asi` and `LuzMenu.asi` |
| `tests` | `coretest`, and `uishot` / `menushot`: each card drawn off screen into PNGs |

Built with LuzHook (see its README); `tools\test.ps1` runs every test.
