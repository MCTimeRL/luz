// LuzHook SDK: the functions LuzHook.dll exports to plugins (.asi).
//
// The shape follows Script Hook V's SDK on purpose: register a script, loop
// with WAIT, call natives by their 64-bit id. Link against LuzHook.lib.
#pragma once
#include <windows.h>
#include <cstdint>
#include "types.h"

#ifdef LUZHOOK_BUILDING
#define LH_API extern "C" __declspec(dllexport)
#else
#define LH_API extern "C" __declspec(dllimport)
#endif

// ---- Scripts --------------------------------------------------------------
// A script's main function runs as a fiber on the game's script update
// thread. It must loop forever and call scriptWait() every iteration.
LH_API void scriptRegister(HMODULE module, void (*main)());
LH_API void scriptUnregister(HMODULE module);
// Gives the frame back to the game; resumes after at least `ms` milliseconds
// (0 = next frame). Only valid inside a script's main fiber.
LH_API void scriptWait(DWORD ms);
#define WAIT(ms) scriptWait(ms)

// ---- Natives --------------------------------------------------------------
// Natives are called by their 64-bit id (see natives.h). Only from a script
// fiber. nativeCall returns the result cells (up to 16).
LH_API void nativeInit(uint64_t id);
LH_API void nativePush64(uint64_t cell);
LH_API uint64_t* nativeCall();
// TRUE when the id was found in the running game.
LH_API BOOL nativeExists(uint64_t id);

// ---- Keyboard and pad -----------------------------------------------------
// Called on the script thread for each key transition while the game window
// has focus. Same signature as Script Hook V's KeyboardHandler. Pad buttons
// (see getPadState: XInput, and SDL 3 under larp) arrive here too, as VK_GAMEPAD_A ... VK_GAMEPAD_VIEW
// (winuser.h): A B X Y, the shoulders, the triggers, the d-pad, Menu and View.
// No keys reach plugins while LuzHook's console is open.
typedef void (*KeyboardHandler)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended,
                                BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
LH_API void keyboardHandlerRegister(KeyboardHandler handler);
LH_API void keyboardHandlerUnregister(KeyboardHandler handler);
// Keeps input from the game for this frame: call it every frame you need it
// (it lapses on its own). The game reads the keyboard through the layer, which
// is blocked for every key; for pads only the d-pad, A and B are blocked: Xbox
// pads read through XInput, and under larp every pad it reads through SDL 3.
#define LH_BLOCK_KEYBOARD 1
#define LH_BLOCK_PAD_NAV 2
// The mouse: the game's cursor stays where it is (GetCursorPos answers the same point, SetCursorPos and ClipCursor
// do nothing), its raw mouse input reads as no movement and no buttons, and the wheel doesn't reach it.
#define LH_BLOCK_MOUSE 4
LH_API void blockGameInput(uint32_t what);
// Keeps one key (a virtual-key code) from the game for this frame; call it every frame, per key, as above. Other keys
// still reach the game (LuzMenu keeps its own keys from the game with it).
LH_API void blockGameKey(int vk);
// Every pad LuzHook reads, merged: XInput pads (Xbox pads, and anything
// DS4Windows or Steam shows as one) and, under a layer that reads controllers
// through SDL 3 (larp), the pads it sees, PlayStation pads included. Same layout
// as XINPUT_GAMEPAD: XINPUT_GAMEPAD_* button bits (A is cross, B circle), sticks
// -32768..32767 with up and right positive, triggers 0..255. Never blocked.
// FALSE, all zero, without a pad. Script thread only (from a script fiber or a
// keyboard handler): the merged state is kept without a lock.
typedef struct LhPad {
    WORD buttons;
    BYTE leftTrigger, rightTrigger;
    SHORT thumbLX, thumbLY, thumbRX, thumbRY;
} LhPad;
LH_API BOOL getPadState(LhPad* out);

// ---- Overlay drawing ------------------------------------------------------
// GTA VI has no script drawing natives, so LuzHook draws a 2D overlay on top
// of the game window. Coordinates are 0..1 of the window, origin top left.
// Draw every frame you want it shown; the list is cleared each frame.
// rgba = 0xRRGGBBAA (alpha 0 = skip, anything else is drawn).
LH_API void drawRect(float x, float y, float w, float h, uint32_t rgba);
// size: text height as a fraction of window height. align: 0 left, 1 centre, 2 right.
LH_API void drawText(const char* utf8, float x, float y, float size, uint32_t rgba, int align);
// A PNG, JPEG, BMP, GIF or TIFF file; a relative path is relative to mods\Luz
// (where the plugins are). Returns a texture id for drawImage, or -1 when the file isn't there.
// Load once, draw every frame.
LH_API int createTexture(const char* utf8Path);
// h <= 0 keeps the image's aspect ratio. opacity 0..1.
LH_API void drawImage(int texture, float x, float y, float w, float h, float opacity);
// A message in the corner of the screen for a few seconds; up to five stack.
// Any thread.
LH_API void showNotification(const char* utf8);

// ---- Spawning -------------------------------------------------------------
// Creates an object, vehicle or ped and waits for it (a few frames): only from a script fiber, as it calls
// scriptWait. Model keys are the game's 64-bit keys (GET_ENTITY_MODEL in the console shows one), not 32-bit
// hashes. FALSE when the game refused it or this game build is unknown; LuzHook.log says why.
typedef uint32_t LhSpawnTask;
LH_API BOOL spawnObject(uint64_t modelKey, Vector3 pos, Object* out);
LH_API BOOL spawnVehicle(uint64_t modelKey, Vector3 pos, float heading, Vehicle* out);
LH_API BOOL spawnPed(uint64_t modelKey, Vector3 pos, float heading, Ped* out);
// The same without waiting inside your tick: begin, then pollSpawn once per tick (0 returned on refusal; pollSpawn
// returns 1=ready, 0=pending, -1=failed or timed out). The blocking calls above hold your script for the several
// frames the game needs, which shows as a hitch. What a cancelled, timed-out or unloaded plugin's task creates is
// deleted again; pollSpawn(0, nullptr) does that for finished ones. Script fiber only.
LH_API LhSpawnTask beginSpawnObject(uint64_t modelKey, Vector3 pos);
LH_API LhSpawnTask beginSpawnVehicle(uint64_t modelKey, Vector3 pos, float heading);
LH_API LhSpawnTask beginSpawnPed(uint64_t modelKey, Vector3 pos, float heading);
LH_API int pollSpawn(LhSpawnTask task, Entity* out);
LH_API void cancelSpawn(LhSpawnTask task);
// Deletes ENTITY (one your plugin created) when your plugin is unloaded, as on a reload (Insert): a puppet or a car
// that only your plugin drives doesn't stay behind. From a script fiber. Untrack it when you delete it yourself or
// hand it over to the game.
LH_API void entityTrack(Entity entity);
LH_API void entityUntrack(Entity entity);
// Gives a ped one weapon, as the game's own weapon cheats do, and waits for it (a few frames): only from a script
// fiber. weaponKey is the 32-bit joaat of the uppercase WEAPONSPEC_* name (WEAPONSPEC_PISTOL_SERVICE_DEFAULT,
// 0x63701876, is the Duke 1922), the key HAS_PED_GOT_WEAPON and SET_CURRENT_PED_WEAPON take too. FALSE when the
// game refused it or this build is unknown; LuzHook.log says why.
LH_API BOOL giveWeapon(Ped ped, uint32_t weaponKey);
// giveWeapon without waiting: poll the task with pollSpawn (no entity comes out; 1 = given).
LH_API LhSpawnTask beginGiveWeapon(Ped ped, uint32_t weaponKey);

// ---- Appearance (outfits and kits) ----------------------------------------
// One equipped kit entry read from MISC::_GET_EQUIPPED_ITEM_KIT_DATA_FOR_PED (clothing, hair, tattoo, jewelry, glasses).
typedef struct LhOutfitKit {
    uint32_t kit;      // kit / item hash
    uint32_t variant;  // variant / palette sub-hash (0 when default)
    uint32_t flags;    // engine metadata dword 2
    uint32_t extra;    // engine metadata dword 3
} LhOutfitKit;
// Reads all currently equipped kit entries of PED by inspecting the managed array returned by
// MISC::_GET_EQUIPPED_ITEM_KIT_DATA_FOR_PED on the same script tick (SEH-protected, no build-specific RVAs).
// Writes up to CAP entries into OUT and returns the total equipped count, or -1 if unavailable or unreadable.
// Script fiber only.
LH_API int getPedOutfitKits(Ped ped, LhOutfitKit* out, int cap);
// Builds a temporary outfit collection, inserts KITS[0..COUNT-1] as packed {kit, variant} items, populates
// optional BASEOUTFITHASH, streams/fetches the collection (_FETCH_OUTFIT_COLLECTION_KITS_ASYNC), equips it onto PED
// (_ADD_INVENTORY_ITEM_TO_PED), and keeps the collection alive until streaming finishes (call pollPendingOutfits()
// periodically or it is pumped automatically). Never mutates story PERSCHAR records. Script fiber only.
LH_API BOOL applyPedOutfitKits(Ped ped, uint32_t baseOutfitHash, const LhOutfitKit* kits, int count, int flags);
// Pumps pending async outfit collection streaming tasks and runs final ped equip + cleanup. Script fiber only.
LH_API void pollPendingOutfits();

// ---- Shared world helpers (vehicle mods & nearby entity arrays) -----------
// Reads equipped vehicle mod-item hashes (paint, wheels, spoilers, liveries, tuning) from
// VEHICLE::_GET_MOD_ITEMS_ON_VEHICLE and the current vehicle base/preset item from VEHICLE::_GET_CURRENT_VEHICLE_ITEM
// (SEH-protected, no build-specific RVAs). Writes up to CAP hashes into OUTITEMS, optional base hash into OUTBASEITEM,
// and returns the total equipped count (or -1 if unavailable or unreadable). Script fiber only.
LH_API int getVehicleModItems(Vehicle veh, uint32_t* outItems, int cap, uint32_t* outBaseItem);
// Applies optional PRESETHASH (_APPLY_VEHICLE_PRESET_BY_HASH, comp+0x2E4; never pass +0x2E0 baseItem!)
// and reconciles equipped mod items on VEH via _REMOVE_MOD_ITEM_FROM_VEHICLE and _ADD_MOD_ITEM_TO_VEHICLE. Script fiber only.
LH_API BOOL applyVehicleModItems(Vehicle veh, uint32_t presetHash, const uint32_t* items, int count);
// Reads nearby peds (VEHICLES == FALSE, GET_PED_NEARBY_PEDS) or nearby vehicles (VEHICLES == TRUE,
// GET_PED_NEARBY_VEHICLES) around CENTER from GTA VI's managed entity value-array (SEH-protected).
// Writes up to CAP valid handles into OUT and returns the total count, or -1 if unavailable. Script fiber only.
LH_API int getNearbyEntities(Ped center, BOOL vehicles, Entity* out, int cap);

// ---- Runtime world state helpers (S3.9 IPL Swiss-Table & Interior EntitySets) ----
// One IPL entry read from GTA VI 1.0.2.1's internal IPL Swiss-Table (image + 0x9DF7928 / 0x9DF7930).
typedef struct LhIplEntry {
    uint64_t hash;   // 64-bit IPL hash (STREAMING::REQUEST_IPL_HASH / REMOVE_IPL / IS_IPL_ACTIVE_HASH)
    uint8_t active;  // 1 when state != 3 (requested/active), 0 when explicitly removed (state == 3)
} LhIplEntry;
// Reads all occupied IPL override entries from the engine IPL Swiss-Table on build 1794606036 (SEH-protected).
// Writes up to CAP entries into OUT and returns the total occupied count, or -1 on unknown build / unreadable table.
// Script fiber only.
LH_API int getActiveIpls(LhIplEntry* out, int cap);
// Reads all active 32-bit EntitySet hashes of INTERIORID from the CInteriorProxy pool on build 1794606036
// (SEH-protected). Writes up to CAP hashes into OUTSETS and returns the total active count, or -1 if unavailable.
// Script fiber only.
LH_API int getInteriorEntitySets(int interiorId, uint32_t* outSets, int cap);

// ---- Story ----------------------------------------------------------------
// Runs the story cheat "playercash" (+$250,000; the carried cash stops at its cap). From a script fiber. FALSE when
// it did not run (unknown game build, no cheat object yet); LuzHook.log says why.
LH_API BOOL addStoryCash();
// Sets the story cash (what the player carries) to exactly AMOUNT, 0 to 999,999,999. From a script fiber. 1 done;
// 2 not yet: LuzHook is still finding the cash in the game's memory (the first call starts that; it takes a few
// seconds), call again in a later frame; 0 it could not (unknown build, no cash entry found, the game did not count
// it); LuzHook.log says why.
LH_API int setStoryCash(long long amount);
// S15: O(1) split read of story currency_cash (0x7C407083) into pocket (0x7B78A969) and BuckMe bank_checking
// (0x33D93B8C). Returns a bitmask: bit 0 = pocket entry present, bit 1 = bank_checking entry present (0 on failure).
// Script fiber only.
LH_API int getStoryCashSplit(long long* outPocket, long long* outBank);
// S15: Sets ONLY the specified currency_cash container (0x7B78A969 pocket or 0x33D93B8C bank_checking) to AMOUNT
// (0..999,999,999). Returns 1 done, 2 searching, -1 container entry missing (e.g. $0 fresh save without bank_checking),
// 0 failed. Script fiber only.
LH_API int setStoryCashSlot(uint32_t slotHash, long long amount);
// S15: Atomically adds DELTA (positive or negative) to ONLY the specified currency_cash container (pocket or
// bank_checking), verified against _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_GUID. Writes the new balance into
// OUTNEWBALANCE when non-null. Returns 1 done, 2 searching, -1 slot missing, 0 failed/insufficient funds.
// Script fiber only.
LH_API int addStoryCashSlot(uint32_t slotHash, long long delta, long long* outNewBalance);
// S15: O(1) SEH-protected read-only lookup in GTA VI 1.0.2.1's fwui g_uiBindingRoots Swiss-Table (game+0x09E24948).
// Pass a case-sensitive JOAAT32 root hash (e.g. 0x5AF9E133 UiHomeScreenApp, 0xAFA5C049 UiPaymentApp / BuckMe,
// 0xDBC891B6 UiCellphoneApplicationBase). Returns the ScriptDataSource* address or 0 when not currently registered.
// Safe from script fiber or render thread (pure read-only under SEH, zero natives, zero VirtualQuery).
LH_API uint64_t getUiBindingRoot(uint32_t bindingRootHash);
// Convenience predicate: returns TRUE iff BINDINGROOTHASH is currently registered in fwui's live binding table.
LH_API BOOL isUiBindingRootActive(uint32_t bindingRootHash);
// The dev console's `flow` command (docs/research.md), also outside dev mode: LINE is what follows "flow" ("" for the status,
// "active 300", "pass 0x1234ABCD", "arm 0x1234ABCD"). Its output lines go into OUT, separated by '\n' and cut to
// CAP bytes. Returns 1 when no output line is an error. Build 1.0.2.1 only; script thread only (from a script
// fiber).
LH_API int flowRun(const char* line, char* out, int cap);

// ---- Misc -----------------------------------------------------------------
// The game executable's PE timestamp (1794606036 = Xbox Series 1.0.2.1).
LH_API uint32_t getGameVersion();
// LuzHook's own version, 0xMMmmpp.
LH_API uint32_t getHookVersion();
// LuzHook's full SemVer string (e.g. "1.0.0-rc.1"), UTF-8 into OUT, cut to CAP bytes; returns the whole length.
LH_API int getHookVersionString(char* out, int cap);
// Writes a line to LuzHook.log (mods\Luz\LuzHook.log).
LH_API void logLine(const char* utf8);
// Address of the mapped game image (for advanced plugins).
LH_API void* getGameBase();
// For a bug report: the natives bound in this game; the layer ("larp (larp.exe; game image
// larp-image-....dll)"); LuzHook.log's full path. The texts are UTF-8 into OUT, cut to CAP bytes; they return the
// whole length.
LH_API int getNativeCount();
LH_API int getLayerName(char* out, int cap);
LH_API int getLogPath(char* out, int cap);
// Which engine functions found by byte pattern (pin, unpin, script_call, newobj, the GC heap
// globals) resolved in this game: "6 of 6 engine patterns resolved", or "...; not found: NAME, ...". UTF-8 into
// OUT, cut to CAP bytes; returns the whole length.
LH_API int getPatterns(char* out, int cap);

// ---- Plugins and Luz ------------------------------------------------------
// Reloads every plugin, as Insert does: at the end of this tick, after the scripts ran. Any thread. The plugin that
// asks is reloaded too: its script ends (its fiber is deleted) and its DllMain gets DLL_PROCESS_DETACH.
LH_API void pluginsReload();
// The .asi files of the last load, in the order they were tried, loaded or not.
LH_API int getPluginCount();
// Plugin INDEX: its file name ("LuzMenu.asi", UTF-8) into NAME, cut to CAP bytes; ERROR gets 0 when it loaded, else
// the Windows error LoadLibrary gave. Returns the name's whole length, or -1 for an INDEX past the end. Any thread.
LH_API int getPluginInfo(int index, char* name, int cap, uint32_t* error);
// mods\Luz, LuzHook's home (UTF-8 into OUT, cut to CAP bytes; returns the whole length): the plugins, their
// .luz.json manifests, settings\ (LuzHook.ini, Luz.ini, LuzMenu.ini ...), LuzHook.log. Any thread.
LH_API int getHomePath(char* out, int cap);
// TRUE in dev mode (settings\LuzHook.ini dev=1, read when the game starts): the console (`), the tracer, dev\.
LH_API BOOL isDevMode();
// The last crash report LuzHook wrote in mods\Luz\crash that nobody has acknowledged yet, as "key=value" lines into
// OUT (UTF-8, cut to CAP bytes): kind (crash, or no-report for a game that ended without a clean exit and without a
// report), summary (the exception and where), suspect (the plugin that most likely caused it, may be empty), folder
// (the report's folder). Returns the whole length, 0 when there is none. Any thread.
LH_API int getLastCrash(char* out, int cap);
// Marks the last crash report as seen: getLastCrash returns 0 until the next one.
LH_API void ackLastCrash();

// ---- Save-game backups (mods\Luz\saves; 20 kept) -----------------------------------------------------------------
// Copies the game's save folder now, before something risky. REASON names it ("before-flow-jump"). 1 when it was
// copied, 0 when not (no save folder found, a file not readable). Any thread; takes a moment (the saves are ~1 MB).
LH_API int savesBackup(const char* reason);
// The backups, newest first, one per line: "NAME<TAB>REASON" (NAME is yyyyMMdd-HHmmss-reason). Returns the whole
// length; OUT gets it cut to CAP bytes. Any thread.
LH_API int getSaveBackups(char* out, int cap);
// Puts backup NAME back at the next game start, before the game reads its saves (the saves it replaces are kept
// beside them as saves-before-luz-<time>). 1 when NAME exists. Tell the player to restart the game.
LH_API int savesRestore(const char* name);
// The game's save folder LuzHook backs up (UTF-8), "" when none was found.
LH_API int getSavesPath(char* out, int cap);

// ---- Live GXT text overrides (build 1794606036, hot-reload safe) --------------------------------------------------
// Installs the GXT lookup detours (0x015047C0 & 0x0375D280). Idempotent; returns TRUE when active.
LH_API BOOL textOverrideInit();
// Registers a custom UTF-8 string for a 32-bit GXT hash (pass nullptr/"" to remove). Also makes DOES_TEXT_LABEL_EXIST
// return TRUE for that hash so native _UI_PROMPT_* entries can display custom labels.
LH_API void textOverrideSetHash(uint32_t gxtHash, const char* utf8);
// Registers a case-insensitive live match replacement (e.g. "TALK" -> "CHARAKTER TAUSCHEN"), active only while
// textOverrideSetActive(TRUE) is set (e.g. while targeting the co-op partner).
LH_API void textOverrideSetMatch(const char* origUtf8, const char* replacementUtf8);
// Fast atomic gate for match overrides (cleared automatically on Insert plugin reload).
LH_API void textOverrideSetActive(BOOL active);
LH_API void textOverrideClear();
// Looks up a localized UTF-8 string directly via the engine's GXT table (0x0375D280). Returns static/engine string
// pointer or nullptr if not yet initialized / key missing. Script fiber only.
LH_API const char* textLookupGxtHash(uint32_t gxtHash);
// Enables/disables capture of live plausible dialogue/subtitle GXT strings (zero overhead when FALSE).
LH_API void textCaptureSubtitles(BOOL enable);
// Pops the newest captured dialogue/subtitle string (returns UTF-8 length, 0 when empty).
LH_API int textPopRecentSubtitle(uint32_t* outHash, char* outUtf8, int capUtf8);

// ---- Smartphone UI Binding Inspection & Co-op Split Bridge (build 1794606036) -----------------------------------
// Reads story cash split (pocket vs bank_checking), safely inspects active UiHomeScreenApp / UiPaymentApp binding roots.
LH_API int getStoryCashSplit(long long* outPocket, long long* outBank);
LH_API int setStoryCashSlot(uint32_t slotHash, long long amount);
LH_API int addStoryCashSlot(uint32_t slotHash, long long delta, long long* outNewBalance);
LH_API uint64_t getUiBindingRoot(uint32_t bindingRootHash);
LH_API BOOL isUiBindingRootActive(uint32_t bindingRootHash);
LH_API int pollNativePhoneUi(int tryInjectTiles, int tryInjectPayee, const char* partnerName,
                             int* outFocusedIdx, int* outAppCount, int* outPayeeCount);
