# Changelog

## Unreleased

- `src/outfit.cpp`: removed blacklisted `VI_REQUEST_PED_OUTFIT_ASYNC` (`0x0D705C30D6E46F42`) fallback in `applyPedOutfitKits`, keeping synchronous `_SET_PRESET_OUTFIT_FOR_PED` only.
- `src/cash.cpp`: hardened cash & bank account lookup for story/HUD/inventory layouts — adds SEH-guarded Swiss-table bucket/entry traversal (`collectFromBucketOrEntrySEH`, `scanCashSwissMapSEH`, `scanInventoryStorageSEH`), `kHudCashHashes`, and additional bank/account slot hashes (`buck_me`, `bank`, `bank_account`, `checking`, `savings`, `shared_cash`, `inventory_bank`).

## 1.0.0-rc.3 · Async Spawns, `beginGiveWeapon` & LuzLink 0.18.1 Parity (2026-12-14)

- New `beginGiveWeapon` in the SDK: `giveWeapon` without waiting inside the plugin's tick, polled with `pollSpawn`.
- 1.0.2.1 async spawns (`beginSpawnVehicle`, `beginSpawnPed`, `beginSpawnObject`), outfit kits/extras, vehicle `presetHash`, S15 phone/cash & real GXT subtitle SDK helpers for LuzLink 0.18.1.
- Spawns that are cancelled, time out or belong to an unloaded plugin are now deleted again; before, the entity stayed in the world.
- A full spawn table refuses the request before the game creates anything.
- Spawning alternating kinds (vehicle, ped, object) no longer searches the whole task type table every time.
- Updated `docs/catalog.json` and website to `Luz 1.0.0-rc.3` and `LuzLink 0.18.1`.

## 1.0.0-rc.2 · LuzLink integration (2026-12-13)

- Added getActiveIpls and getInteriorEntitySets to the LuzHook SDK.
- Updated outfit, cash and overlay handling. The updater now consumes a separate LuzLink component archive.
- Added bilingual co-op setup pages and direct SDK downloads.

## 1.0.0-rc.1 · Luz Installer & In-Game Updates (2026-12-13)

- **Luz Installer & Updater (`LuzInstaller.exe`, `installer/`):** Native C++20 Direct2D/Win32 app in the Luz neon-glass look (DE & EN, zero runtime dependencies, self-installing to `%LOCALAPPDATA%\Luz\` with Start Menu shortcut, Apps & Features uninstall entry, `luz://` URI handler, and self-update).
  - **VODKA auto-detection:** Automatically detects running `vodka.exe`, AmericasLauncher (`config.json`), `LARP_MODS_DIR`, and common game folders; auto-creates `mods\` and `mods\Luz\` if missing; modularly structured for future runners.
  - **Strict dependency graph:** `LuzHook` is enforced as the required base for `Luz`, `LuzMenu`, and `LuzLink` (including `minVersion` upgrades on updates and dependent warnings on removal); SHA-256 verification (`bcrypt`) and path-safe `miniz` ZIP extraction; migrates conflicting ViceHook files to `_before-luzhook-<time>` while preserving `mods\Luz\settings\`.
  - **Central catalog (`docs/catalog.json`):** Served via GitHub Pages with raw GitHub fallback; supports Pre-Release and Stable channels.
- **In-Game Updates & Live Hot-Reload (`LuzHook.dll` + `Luz.asi`):**
  - `Luz.asi` checks `catalog.json` asynchronously on start (read-only, zero telemetry, toggleable in `Luz → Settings → Updates`), shows a toast notification, `↑ version` badges in Mods, and a dedicated **Updates** tab (`F3`) to launch `LuzInstaller` directly.
  - `LuzHook.dll` writes `mods\Luz\settings\runtime-session.json` (PID, HWND, exact command line & working directory) and listens on zero-CPU Win32 events (`Local\LuzHook_Reload_<pid>` & `Local\LuzHook_CleanExit_<pid>`): plugin updates (`Luz`, `LuzMenu`, `LuzLink`) hot-reload live in the running game and return focus automatically; `LuzHook.dll` updates offer a clean automatic VODKA restart (preserving exact launch parameters and preventing false Safe-Start alarms) or staging to apply on game exit.

## 1.0.0 · in testing

The first coordinated package contains LuzHook, Luz, LuzMenu, the SDK and the installer. In-game verification is pending.

- Shared glass panels, five skies, reduced motion and a welcome banner.
- A session history for notifications, with a timer and repeat counts.
- Mod artwork, favourites, profile icons and a clearer review after an unexpected exit.
- Six opt-in HUD elements, with a vehicle-only mode and two speedometer styles.
- Plugin reload removes the entities plugins tracked (`entityTrack`). Until now LuzHook refused its own native calls
  there, so a puppet stayed standing. LuzMenu hides its HUD under every Luz card (LuzLink too), not only under Luz.
- Offline tests cover both menus and their persistence, the notification feed, safe start and plugin reload.

### Earlier development milestones

**LuzHook: every native named.** The table's 4,569 unnamed natives take names from the public lists of rage.tools,
VISE and NotHGM, and every native its other known names as aliases (10,387 names for 6,829 natives; console, `trace`,
`natives.h`). Old names, `_0x<id>` included, keep working. `tools/merge_names.py` builds
`data/natives-names-1794606036.json`; `natives.h` now carries parameter names where known (NOTICE.md).

**LuzHook: entityTrack / entityUntrack.** A plugin hands LuzHook entities it created; when the plugin is unloaded
(a reload, Insert) LuzHook deletes them, as a plugin's DllMain may not call natives. For LuzLink's puppet (H2).
Not run in game yet.

**LuzHook: the console with the mouse.** Monospaced text; the wheel scrolls, drag selects, double and triple
click take a word or a line, Ctrl+C / right click copy, a right click without a selection pastes, suggestions
are clicked. While it is open the mouse doesn't reach the game (new `LH_BLOCK_MOUSE`: the cursor position
frozen for the game, its raw mouse input quiet, the wheel taken). Not run in game yet.

**LuzMenu: the Vehicle tab, and cash to the dollar.** Not run in game yet.
- Vehicle tab (`[vehicle]` in LuzMenu.ini): body and engine live (typed to set, pinned to keep whole), repair and
  wash; indestructible, repairs itself, always clean, seatbelt; engine power x1–x10, top speed to 300 %, grip,
  cruise control (the speed pinned is held until you brake), nitro on Shift, gravity in the air, lights, locked,
  engine keeps running, visibility; flip, boost, jump, stop, engine and doors, into the nearest vehicle, explode.
  Pages: looks (paint, tint, neon, wheels, rims), performance parts by number, and spawning any of the game's
  vehicles by category. The card's top shows the vehicle you are in, its body and your speed. Reset per tab.
- Cash on the Player tab is a live value: type an amount and it is set exactly, pin it and it stays. LuzHook's new
  `setStoryCash` (src/cash.cpp; console `cash N`) finds the game's cash entries once (a few seconds), proves them
  against the game's own count and writes them; nothing is written that the game doesn't then count.

**One repository:** acuteflower/luz holds the whole family (this repository, renamed from luzhook); luzmenu is
archived. One website with a page each for LuzMenu and LuzHook, one README, made by brand/site from the graded
in-game screenshots in brand/shots. tools/package.ps1 makes each release's downloads (the whole package, the SDK,
Luz.asi and LuzMenu.asi alone, checksums); tools/release.py puts them on GitHub as a draft. examples/ has the
example manifest and the HUD presets.

**The Luz wordmark:** one neon tube that writes "luz", and two sparks of light. brand/wordmark.py is its single
source: the SVGs for GitHub and the pages, and luz/src/ui/wordmark.inc, which Luz and LuzMenu draw as a neon sign
where the script "luz" was. The pages and READMEs of luz, luzmenu and luzhook are rebuilt around it, with Luz as the
family's home and the previews drawn over in-game screenshots.

**LuzHook: crash reports, save backups, in-game tests, before / after** (docs/safety.md, docs/dev-mode.md).

- Crash reports: a crash leaves `mods\Luz\crash\<time>\` with report.txt (the exception, the module and offset, the
  plugin whose script ran, the last 64 natives plugins called, by name, the plugins, a rough stack), a minidump, the
  log and the settings. A game that ended with neither a report nor a clean exit keeps its log for the next start.
  `getLastCrash` / `ackLastCrash` let Luz show it once.
- Save backups: the game's save folder (VODKA and larp: `%LOCALAPPDATA%\larp\data\7952987A\saves`) goes to
  `mods\Luz\saves` when the game starts, if it changed, and before the console's flow jumps and cash; 20 kept.
  `savesBackup`, `getSaveBackups`, `savesRestore` (at the next start, the replaced saves kept), `getSavesPath`;
  console `saves`.
- In-game tests: console `test`, `expect`, `press`; `LuzTest.log`; `tests\ingame\*.run` and `tools\ingame.ps1`.
- Before / after: console `snap` and `diff` (about 330 named getters and chosen memory; `LuzDiff.log`).
- The native table names 207 more natives, from modpapi's NativeDB (CC BY 4.0); every unnamed native has its outside
  hints in docs/research/agent/sources/unnamed-hints.jsonl.

**LuzMenu 0.3:** the Player tab's stage B (luz/docs/luzmenu-konzept.md 5.5). Not run in game yet.

- New rows: maximum health 50 to 500 %, healing by itself x0 to x20, stamina use 0 to 300 %, clean up (blood, dirt,
  wetness); gliding 0 to 100 % (falls held at 40 down to 2 m/s); swimming speed x1 to x5; how fast you are wanted
  0 to 300 %. Running speed now goes to x5.
- Held keys repeat (LuzHook reports a key once): 4 and 6 run on, faster and faster; Up and Down scroll.
- LuzHook.log gets the raw vitals and stamina once a minute while they change, to name the vitals.
- Research agent: docs/forschungsagent.md (a local model that names natives offline, writing only to
  docs/research/agent/), tools/native_handler.py (a native's handler disassembled; its siblings by shared engine
  functions) and tools/research_check.py (checks the agent's files).

**LuzMenu 0.2:** the Player tab, rebuilt (luz/docs/luzmenu-konzept.md, section 5, stage A). Not run in game yet.

- Every value is a slider over a range: 4 and 6 (faster while held), typed digits, Del for the game's value (marked on
  the slider), 5 between the game's and yours.
- Live values (health, stamina, wanted level, the six vitals on a page of their own) show the game's and can be pinned.
- Rows: health, stamina, vitals, fill up; Invincible, falling over; running speed x0.5 to x3, jump height x1 to x10;
  wanted level, highest wanted level, who ignores you, visibility 0 to 100 %; cash, +$250,000; reset.
- Gone from the tab: Never wanted, Police ignore you, Everyone ignores you, Unlimited stamina, Super jump and Run (all
  in the rows above), Hold in place, Launch up and Bring the other character (to later tabs).
- LuzMenu.ini keeps values as they read (`runRate=1.85`) and pins in `[pin]`; LuzMenu.luz.json follows, so Luz shows
  the new rows. Settings from LuzMenu 0.1 are not carried over.

## LuzHook 0.1.0 (2026-12-12)

The Luz family in one repository and one build: LuzHook, Luz 0.4 and LuzMenu 0.1. Not run in game yet as a whole.

**LuzHook**, from ViceHook 0.9.0 (Ethan Aldrich, MIT), with only what the Luz family needs:

- **Kept:** finding the game under every layer, native binding by id, plugin scripts on the game's script thread,
  keyboard and pads (XInput and the layer's SDL 3 pads), input blocking, the overlay, spawning, giving weapons, the
  story cash cheat, the story flow, the engine patterns, hot reload, the NativeDB and LuzMenu's lists (`data/lists`).
- **New:**
  - Plugins live in `mods\Luz`, settings in `mods\Luz\settings`, the log in `mods\Luz`. The layer loads only what is in
    `mods` itself, so a plugin never loads twice.
  - `pluginsReload`, `getPluginCount` and `getPluginInfo`: a plugin (Luz) reloads the plugins and sees which loaded and
    why one did not.
  - `getHomePath` and `isDevMode`.
  - **Dev mode** (`settings\LuzHook.ini` `dev=1`, or Luz > LuzHook): the native console (\`) and the native tracer, their
    files in `mods\Luz\dev`. Off for players.
  - LuzHook steps aside when `ViceHook.dll` is loaded too (both would hook the same tick), and says so in the log.
  - SDK names of its own: `LH_API`, `LH_BLOCK_*`, `LhPad`, `lh::invoke`. `nativecaller.h` also serves plugins that bind
    the exports at run time (`LUZHOOK_RUNTIME`, `lh::g_native`).
  - `tools/install.ps1`: installs into a layer's mods folder and moves ViceHook, ViceMenu and the files of Luz from
    before `mods\Luz` aside; `tools/test.ps1`: every offline check, as CI runs them.
- **Left out:** the Lua mod loader, its template and Garage; ViceMenu (LuzMenu takes its place) and its zh-CN texts and
  update check; ViceHook's installer, release tooling and branding.

**Luz 0.4** (the mod manager, F3):

- Lists the plugins in `mods\Luz` and the layer DLLs in `mods`, with every manifest in `mods\Luz`.
- LuzHook has a row of its own: always on, its settings (dev mode) from `LuzHook.luz.json`.
- Applies at once through `pluginsReload`; no Insert key press any more.
- Its files in `mods\Luz\settings` (Luz.ini, profiles.txt, session.txt).

**LuzMenu 0.1** (the trainer, F2): Player and Settings tabs, `settings\LuzMenu.ini` read live; natives through
LuzHook's `natives.h`.

ViceHook's own history up to 0.9.0 is in this repository's git history and at
[github.com/0x000NULL/vicehook](https://github.com/0x000NULL/vicehook/blob/main/CHANGELOG.md).
