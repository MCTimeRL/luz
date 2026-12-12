# Crash reports and save backups

LuzHook keeps two things for when something goes wrong: a report of each crash, and copies of your saves.

## Crash reports

When the game crashes, LuzHook writes a folder `mods\Luz\crash\<date-time>\`:

| File | What is in it |
|---|---|
| `report.txt` | The exception and where (module + offset), what was read or written, the plugin whose script was running, the plugin most likely to blame, the registers, the return addresses on the stack that fall in a module, the last 64 natives plugins called (with their names, newest first, and which plugin called them), the plugins. |
| `minidump.dmp` | A minidump for a debugger (WinDbg, Visual Studio). |
| `LuzHook.log`, `*.ini` | The log of that session and the settings at the time. |

`mods\Luz\crash\last.txt` names the newest one; Luz shows it once at the next start (`getLastCrash`, then
`ackLastCrash`). The 10 newest reports are kept.

Some crashes skip every handler (the layer ending the process, a fail-fast, the game killed). LuzHook notices at the
next start that the last session neither ended nor wrote a report, and keeps that session's `LuzHook.log` and
`breadcrumbs.txt` (the running plugin and its last natives, written every 10 seconds) in
`mods\Luz\crash\<date-time>-no-report\` before the new log begins.

The game's own crash handling (or the layer's: VODKA writes `crashes.log` in its data folder) still runs after
LuzHook's.

## Save backups

The game keeps its saves in one folder; under VODKA and larp that is
`%LOCALAPPDATA%\larp\data\7952987A\saves` (darner: `%LOCALAPPDATA%\darner\data\...`; a layer that sets
`LARP_DATA_DIR` moves it, and `saves=PATH` under `[LuzHook]` in `settings\LuzHook.ini` overrides it). The whole folder
is about 1 MB.

LuzHook copies it to `mods\Luz\saves\<date-time>-<reason>\`:

- when the game starts, if the saves changed since the last copy (`start`);
- before the console's story jumps (`flow pass`, `post`, `jump`, `arm`) and `cash`, at most every 2 minutes;
- when a plugin asks (`savesBackup("before-...")`), or from the console: `saves backup [REASON]`.

The 20 newest are kept.

### Undo

A backup goes back at the next game start, before the game reads its saves: from the console
`saves restore NAME` (`saves` lists the names), from a plugin `savesRestore(NAME)`. Then quit the game and start it
again. The saves it replaces are not lost: they are kept beside the save folder as `saves-before-luz-<date-time>`.
LuzHook.log says what it did.
