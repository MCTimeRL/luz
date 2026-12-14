# Writing plugins for LuzHook

A plugin is a DLL named `.asi` in `mods\Luz`. LuzHook loads it from a copy (so the file stays free to replace),
runs its script on the game's script thread, and reloads it on Insert or when a plugin calls `pluginsReload`.
A `<Name>.luz.json` manifest in `mods\Luz` lets Luz show it, describe it and edit its settings
([luz/manifests/luz.schema.json](../luz/manifests/luz.schema.json)).

Two ways to reach the hook: link `LuzHook.lib` (the default, `sdk/inc/main.h`), or bind the exports at run time
as Luz and LuzMenu do (`luz/src/hosts/luzhook.h`, natives with `LUZHOOK_RUNTIME`), so a plugin stays loaded and
does nothing where LuzHook is missing.

### Writing plugins

The SDK is `sdk/inc` plus `LuzHook.lib` (both in the release zip under `SDK/`).

```cpp
#include "natives.h"   // includes main.h, types.h, nativecaller.h

void scriptMain() {
    for (;;) {
        Ped me = PLAYER::PLAYER_PED_ID();
        Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        char text[64];
        snprintf(text, sizeof(text), "%.1f %.1f %.1f", p.x, p.y, p.z);
        drawRect(0.40f, 0.01f, 0.20f, 0.03f, 0x101418E0);
        drawText(text, 0.50f, 0.014f, 0.018f, 0xFFFFFFFF, 1);
        WAIT(0);
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) scriptRegister(module, scriptMain);
    if (reason == DLL_PROCESS_DETACH) scriptUnregister(module);
    return TRUE;
}
```

Build it as a DLL named `*.asi`, x64, linked against `LuzHook.lib`.

| Export | |
|---|---|
| `scriptRegister(module, main)` / `scriptUnregister(module)` | a script's main runs as a fiber on the game's script update thread |
| `scriptWait(ms)` / `WAIT(ms)` | give the frame back; resume after `ms` (0 = next frame) |
| `nativeInit(id)`, `nativePush64(cell)`, `nativeCall()` | call a native by its 64-bit id; `natives.h` wraps all 6,829 |
| `nativeExists(id)` | whether the id was found in the running game |
| `keyboardHandlerRegister(h)` / `Unregister` | key transitions while the game has focus (Script Hook V's signature); pad buttons (XInput, and SDL 3 under larp) arrive as `VK_GAMEPAD_*` |
| `flowRun(line, out, cap)` | the console's `flow` command (`line` is what follows `flow`); output lines in `out`; 1 when none is an error; build 1.0.2.1, script thread only |
| `getPadState(&pad)` | every pad merged (XInput, and the layer's SDL 3 gamepads under larp): buttons, sticks, triggers, in `XINPUT_GAMEPAD`'s layout; script thread only |
| `blockGameInput(LH_BLOCK_KEYBOARD \| LH_BLOCK_PAD_NAV)` | keep keys, or the pad's d-pad, A and B, from the game this frame (call it every frame) |
| `blockGameKey(vk)` | keep one key from the game this frame, the others still reach it (call it every frame) |
| `getNativeCount()`, `getLayerName(buf, n)`, `getLogPath(buf, n)`, `getPatterns(buf, n)` | for a bug report: natives bound, the layer found, `LuzHook.log`'s path, which engine patterns resolved |
| `pluginsReload()`, `getPluginCount()`, `getPluginInfo(i, buf, n, &error)` | reload every plugin as Insert does (any thread; the caller is reloaded too); the `.asi` files of the last load, each with 0 or the Windows error that stopped it |
| `drawRect`, `drawText` | the 2D overlay: coordinates 0..1 of the window, colours `0xRRGGBBAA`; draw every frame |
| `createTexture(path)`, `drawImage(id, x, y, w, h, opacity)` | PNG/JPEG/BMP images on the overlay; `h <= 0` keeps the aspect ratio |
| `showNotification(text)` | a message in the corner for a few seconds |
| `spawnObject(key, pos, &out)`, `spawnVehicle(key, pos, heading, &out)`, `spawnPed(key, pos, heading, &out)` | create an object, vehicle or ped from a 64-bit model key; waits a few frames, so call it from a script fiber |
| `giveWeapon(ped, key)` | give one weapon (key = joaat of the `WEAPONSPEC_*` name), as the game's weapon cheats do; waits a few frames, script fiber only |
| `beginSpawnObject` / `beginSpawnVehicle` / `beginSpawnPed`, `beginGiveWeapon(ped, key)` | the same without holding your script: returns a task (0 = refused); call `pollSpawn(task, &entity)` once per tick (1 ready, 0 pending, -1 failed). The blocking calls above wait several frames, which shows as a hitch |
| `cancelSpawn(task)` | drop a pending task; what it creates is deleted again |
| `addStoryCash()` | run the story cheat `playercash` (build 1.0.2.1); from a script fiber |
| `getGameVersion()`, `getHookVersion()`, `getGameBase()`, `logLine()` | |

### How the GTA VI script VM differs from GTA V

- Natives have no name hashes. Each native's handler carries its own 64-bit id, which it
  writes out when called with a negative argument count. LuzHook reads those ids from the
  game's code at start and binds natives by id, so no addresses are hard-coded: 6,820 of the
  6,829 known ids bind on 1.0.2.1.
- Arguments and results are 8-byte cells. An entity is a 16-byte reference (two cells, `Entity`
  in `types.h`), not an int handle. A `Vector3` is two cells (x and y in one, z in the next).
- Headings are radians. Model keys are 64-bit.
- There is no global array; shared script state lives in module statics.
- There are no script drawing natives (the UI is data-bound), hence LuzHook's own overlay: a
  click-through layered window over the game, drawn with Direct2D. VIctory runs borderless, so
  it shows; it is hidden while nothing is drawn. Where Direct2D has no DC target (Wine; a DXVK `dxgi.dll` without
  `DXGID3D10CreateDevice`), the same picture is painted in software, text with GDI (from Woovie's
  PR #8, tested by them under Wine).

Names in `natives.h` come from the GTA VI NativeDB (see [NOTICE.md](https://github.com/acuteflower/luz/blob/main/NOTICE.md)). Each wrapper
carries the entry's confidence: `verified-*` names are checked in game, `corroborated` ones
match the code layout, `guide` names are unchecked. Argument meanings marked `Any` are unknown.


### How it works

1. The layer (VIctory, larp, VODKA, ...) loads `LuzHook.dll` from its `mods` folder before the game starts.
2. LuzHook waits for the layer to map the game (the largest module whose debug record names
   `game_scarlett_master.pdb`, or that is named `victory-image-*` / `darner-image-*` / `larp-image-*`), then scans its
   exception table for native handlers and reads each one's id. The game's TLS slot (the layer redirects the game's
   `gs:[0x58]` loads to it) is found the same way it is used, not assumed: it differs between runs.
3. It detours the handler of `PLAYER_PED_ID`, which nearly every game script calls every frame
   (about 100,000 call sites in 722 programs), and once per game frame (`GET_FRAME_COUNT`
   changes) ticks the plugin scripts there: on the game's update path, with a game script thread
   current. A tick polls the keyboard, switches to each script fiber whose wait is over, and
   publishes the frame's draw list to the overlay. Ticks always happen inside the same game
   script thread (the one calling on most frames, re-elected if it ends), because many ped and
   entity flags are owned by the script thread that set them: one set under another thread
   could not be cleared.
4. It loads every `.asi` in `mods\Luz` (from copies in `%TEMP%\LuzHook`, for hot reload). Each one
   registers its scripts from `DllMain`. Insert, or `pluginsReload`, unloads and loads them all again.

Every native call is guarded: a fault is caught, logged once per native, and returns zeros. A native that faults
3 plugin calls in a row is not called again until the game restarts (it returns zeros at once, and the log says
so): each fault leaves the game mid-call, and hundreds of them end the game (ViceHook issue #9). Console calls are exempt.
