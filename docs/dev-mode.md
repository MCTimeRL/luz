# Dev mode: finding new features

LuzHook's research tools, from ViceHook: the native console and the native call tracer. They are off for
players. Dev mode turns them on: Luz > LuzHook > Developer > Dev mode, or `dev=1` in
`mods\Luz\settings\LuzHook.ini`; it takes effect at the next game start. Their files go to `mods\Luz\dev`.
How to use them to find a feature: [workflow.md](workflow.md).

### Native console

In dev mode, press **`** (the key left of 1) in game. Type a native's name and its arguments; the result shows
below, and every call and result also goes to `LuzConsole.log`. While the console is open, keys don't reach the game
or plugins.

Every native has a name now: the table (6,829 natives) is merged with the public lists of rage.tools, VISE and
NotHGM (`data/natives-names-1794606036.json`, `tools/merge_names.py`, NOTICE.md). A native known under several names
takes each of them, in the console, in `trace` and in `natives.h` (10,387 names in all); `natives.h` notes the
others beside each wrapper. Most of the new names are other people's estimates, unchecked: the confidence label says
on what each rests (`rage.tools estimate low` is a guess, `verified-*` was checked in game). A wrong name only
misleads; check what a native does before relying on it.

```
SET_CLOCK_TIME 12 0 0
GET_ENTITY_COORDS me false          -> $1 = (123.40, -456.70, 21.03)
SET_ENTITY_COORDS me $1 false false false false -1.0
GET_ENTITY_MODEL veh                -> $2 = 0x6B13B6B43F959856   (model keys are 64-bit)
GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD here &0 &1
```

Arguments can be numbers, `true`/`false`, `"text"` (its hash), `me`, `veh` (your vehicle), `here` (your
position), `x y z` for a vector, `$1 $2 ...` for earlier results, and `&0`…`&7` for zeroed buffers, which
are shown after the call (for natives that write through a pointer). Tab completes a name, and the
native's parameter types and confidence show as you type. Also: `find TEXT`, `info NAME`,
`call 0xID cells...` (any id, raw cells), `peek ADDR|$n [bytes]`, `# note`, `help`.
The mouse works while the console is open, and the game doesn't get it: the wheel scrolls, a drag selects (in
the lines or the input line), a double click a word, a triple click a line, Shift+click extends; Ctrl+C copies,
Ctrl+A selects the input, again every line; a right click copies the selection, or pastes without one; a click
on a suggestion takes it; the bar on the right scrolls by dragging. Shift+arrows select in the input, Ctrl+arrows
jump by words.
`overlayshot` saves the overlay's next frame (menus, notifications) as `LuzOverlay.png` in `mods\Luz\dev`, also
while the game is not in front: a capture of the game window doesn't show the overlay.
`spawn object|vehicle|ped KEY` creates one 3 m in front of you (`KEY` is a 64-bit model key, such as one from
`GET_ENTITY_MODEL veh`). `tasktypes [token]`, `pin` and `unpin` are for the spawning research.
`cash` runs the story cheat `playercash` (build 1.0.2.1 only), as LuzMenu's "Add cash" does.

`flow` reads and drives the story flow. Build 1.0.2.1 only: on any other build it answers
`flow only knows build 1.0.2.1` and does nothing. Node ids and ports are written `0x%08X`; a NODE is read as hex
with or without `0x`, as the listings print it; the other numbers (N, PORT, KIND, CODE, the `jump` and `arm`
options) are decimal, or hex with `0x`.

- `flow` status, `flow active [N]` and `flow finished [N]` list node ids (300 by default; a cut list ends in
  `(listed N of M: give a larger N)`), `flow node NODE` shows an active node's entry (its object, the object's
  type, its first 8 qwords). Every `flow` command first prints the program and runner it found; when it finds more
  than one runner, it uses the one with the most active nodes.
- `flow post NODE PORT [KIND]` posts a node event to the runner, as a node does when it completes (KIND 0, the
  default, completes the node; PORT is the joaat of an output name, such as `completed` 0x362E5B2F). It applies on
  the runner's next tick. Refused when the node is not active, while a `flow jump` is watched, while the runner is
  paused (below), and when the current script thread doesn't run the story program (try again).
- `flow guid NODE` shows an active content node's content GUID (32 hex digits, file order), its content name hash
  (known for the story chain to chapter 2 only), node type and the codes it takes, its stored result and whether
  it waits for one.
- `flow pass NODE [CODE]` gives an active content node the content result `CODE` (default 0: `completed`, or
  `option1`; 1..4: `option2`..`option5` where the node type has them), as a mission end does: the content's own
  result handler switches the content off, stores the result, adds its tokens and queues the port, and the
  completion listeners run. For the chain nodes it then sends the pass's Discovery bit and stats-bus messages
  (one of them a frame later). It refuses, changing nothing, unless the node is a content node waiting for its
  result, the code is valid for its type, exactly one flow runner is found, no `flow jump` is watched, the flow
  controller is not busy, the runner is not paused and the console runs on the story script thread. Use it only
  while that mission has not been started (an idle offer): a mission in progress pauses the runner, which is
  refused, but beyond that nothing checks this, and on a running mission it switches the content off under the
  mission's script. The port applies on the runner's next tick (check with `flow active`).
- `flow arm NODE [NODE...] [code=N]` gives each node the pass `flow pass NODE N` gives (code 0 by default), on the
  first frame it is active and waiting for its result while the runner ticks, no `flow jump` is watched and the
  controller is idle; until then it waits, and is checked again on every frame. That is the way to pass a mission
  that starts by itself the moment its node comes on: arm it before the pass that leads to it. A node that turns
  out not to take such a pass (not a content node, or a code its type doesn't take) is dropped with the reason.
  `flow arm` lists the armed nodes and `flow arm clear` drops them. The runner found when arming is re-checked
  every frame (no heap scan): arm again after loading a save.
- The runner is paused (runner object +0x20 = 0) while the game holds it. In the live tests of 2026-12-02 that was
  for as long as a mission was in progress, also one that started by itself the moment its node came on; `pass`
  and `post` then answer `the runner is paused (a mission is probably in progress)`. Such a mission has to be
  passed before it starts. `flow start` would force the runner on under the running mission (the game then
  stopped autosaving): don't.
- Tested in game on 2026-12-02: `flow pass NODE 0` on the story chain's content nodes from Lab Fees up to and
  including `mtl_wake` (the first chapter 2 mission), with `flow post NODE 0xAA19692E` (the joaat of `received`)
  for texts the game did not deliver, took a Lab Fees save to the start of chapter 2; the game autosaved that
  state and loaded it again. The flow's timers only run once the player has control after a load (a key press
  ends the load-in camera).
- Tested in game on 2026-12-10 (0.4.0): under VIctory, from the 'Recalibration' autosave, `flow arm 9FD70CAD
  553AED00 A03CE927` then `flow pass 0xC86B8CD3` (Tourist Trap): the three missions that start by themselves (Home
  Sweet Home, Discharge Time, `mtl_wake`) were each passed on the frame they came on, none started, and the game
  autosaved the chapter 2 entry 4.7 minutes after the first pass. `flow jump 33EE17F7` then reached Girls' Trip in
  192 frames (the flow running again, its content on offer). Under larp: `flow`, `flow ctl` and `flow arm` on an
  offered mission.
- `flow jump` and the save after it (2026-12-10, ViceHook 0.5.0, from the chapter 2 autosave to Girls' Trip): the game's
  autosave queued with `_QUEUE_SAVEGAME_OPERATION 0` afterwards loaded again cleanly. Compared with the [save editor](https://projects.ethanaldrich.net/gta6-save-editor/)'s
  offline skip to the same node, it has the same story %, completions and Discovery bits, but it also dropped 22
  older finished flow ids, reset 22 per-mission stat rows (`6c7628d0`) to 0, and the carried cash was $0 (it may be the story step the
  jump lands on that takes it). The editor's
  offline skip keeps all of those, so it stays the way to skip the story.
- If a script call made by `flow` faults or does not return, or the VM allocator faults, every later `flow` script
  call is refused until the game is restarted: the game's script thread is left mid-call and can't be repaired
  from outside.
- `flow ctl` shows the flow controller (busy byte, IsRunning, current context); `flow stop` and `flow start`
  stop and start the flow. Neither is refused while the runner is paused or a jump is watched.
- `flow jump NODE [NODE...] [flags=30] [restart=1] [timeout=18000]` stops the flow and runs the game's own flow
  jump to those nodes. It runs over many frames; the outcome is printed when the controller is no longer busy
  (or after `timeout` frames); every 600 frames while it runs, a line shows what the job waits on (the
  applier's RequiresUpdate and the content service's lookup queue). A jump that ends with the flow stopped gets
  `StartFlow` when it ended at once or ran with restart=1. It refuses (and calls `StartFlow`) if a garbage
  collection runs while it builds the target set. It runs only on the story script thread, and is refused when
  the content store is not loaded (the job would stall), while an earlier jump is still watched, and while the
  controller is busy. Keep the game unpaused while it runs (its ticker most likely skips a paused game).

For scripted tests, put console lines in `LuzConsole.run` in `mods\Luz\dev`: they run each time the
file changes, even with the console closed, and `wait MS` pauses between them. The output goes to
`LuzConsole.log`.

### In-game tests

A `.run` file becomes a test with three more commands:

- `test NAME` begins one, `test end` ends it with a verdict ("TEST NAME: 5 passed, 0 failed: PASSED", then
  "DONE NAME"). Everything goes to `LuzTest.log` in `mods\Luz\dev`.
- `expect NATIVE args... OP VALUE` calls a native and checks its answer: `expect GET_CLOCK_HOURS == 12`,
  `expect GET_ENTITY_HEALTH me > 0`, `expect IS_ENTITY_DEAD me == false`. `expect $3 >= 1.5` checks an earlier
  result. OP is `==`, `!=`, `<`, `>`, `<=`, `>=` or `~=` (within 1 %).
- `press KEY [N]` sends a key to the plugins as if pressed (down one frame, up the next): `press F2`, `press DOWN 3`,
  `ENTER`, `BACK`, `ESC`, letters, digits, `0x71`. The lines after it wait until the keys are through.

The tests live in `tests\ingame\*.run`. `tools\ingame.ps1 NAME` copies one to `LuzConsole.run`, waits for its
"DONE" in `LuzTest.log` and shows its lines; the exit code is 0 when it passed, 1 when a check failed, 2 when the game
did not answer (`-All` runs all of them, `-Mods` or `LUZ_MODS` names the mods folder; your own `LuzConsole.run` is
kept as `LuzConsole.run.bak`). The game has to run in dev mode.

### Before and after

`snap NAME` records what the game says now: every named getter (GET_ / IS_ / HAS_ / DOES_ / CAN_, about 330) that
takes nothing or an entity, asked about the player ped (`snap NAME veh` or `$n` or a handle for another entity), and
memory ranges named with `@ADDR [BYTES]` (up to 4 KB each). Do something (a LuzMenu option, a mission step, a native),
then `diff NAME` shows every value that changed since, or `diff A B` between two snapshots: the getter with old and
new value, and each changed dword of the memory as int, hex and float. The console shows 30 lines; all of them go to
`LuzDiff.log`. `snap` alone lists the snapshots (16 kept). Unnamed natives are not asked: they may change something.

### Save backups and crash reports

`saves` shows where the game's saves are and the backups in `mods\Luz\saves`; `saves backup [REASON]` makes one
now, `saves restore NAME` puts one back at the next game start. `flow pass / post / jump / arm` and `cash` back up
first (at most every 2 minutes). See [safety.md](safety.md).


### Native call tracer

From the console:

- `trace NAME`, `trace PREFIX*` or `trace 0xID` logs the game scripts' own calls to those natives to
  `LuzTrace.log`: each distinct call with its decoded arguments, its result and the calling script thread.
  Calls from LuzHook and plugins are left out.
- `trace count 10` counts calls to every native for 10 seconds. Doing something in game during the
  count (opening a door, starting a car) shows which natives it uses.
- `trace find V1 V2 ...` (values are decimal or hex with `0x`) hooks every native
  and logs to `LuzTrace.log` each game script call that has one of these values in the low 32 bits of an
  argument or of the result, or in the u32 an argument points to after the call: each distinct argument list
  once per native, at most 6,000 lines. `@FILE` reads whitespace-separated values from a file in
   `mods\Luz\dev`. It replaces a running trace.
- `untrace` stops tracing.

This is the quickest way to work out what an unnamed native does.
