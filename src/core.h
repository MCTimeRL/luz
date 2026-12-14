#pragma once
#include <windows.h>

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

void lhLog(const char* fmt, ...);

// core.cpp
struct NativeInfo {
    uint64_t id;
    const char* name;
    const char* params;  // one letter per parameter: i int, h hash, f float, b bool, a any, e entity, v vector3
    const char* ret;     // "" none, a parameter letter, or "cN" for N raw cells
    const char* confidence;
};
struct NativeContext {
    uint64_t* args;
    uint64_t* ret;
    int32_t argc;
    int32_t retc;
};
using Handler = void (*)(NativeContext*);
const NativeInfo* nativeInfo(uint64_t id);
const NativeInfo* nativeByName(const std::string& upper);
const NativeInfo* nativeTable(size_t* count);
void* nativeHandler(uint64_t id);  // the bound handler (hooks may sit in front of it), or null
bool nativeHooked(uint64_t id);    // LuzHook's own tick hook is on this native
uint8_t* gameBase();
const std::wstring& lhHome();     // mods\Luz: plugins, manifests, settings, LuzHook.log
const std::wstring& lhDevDir();   // mods\Luz\dev: the console's and tracer's files (made on first use)
bool lhDev();                     // dev mode: settings\LuzHook.ini dev=1
void requestReload();              // plugins reload at the end of this tick
void pressKey(int vk, int times);  // script thread: the plugins get VK pressed TIMES (down, then up the next frame)
size_t pressPending();             // keys pressKey has queued that the plugins have not had yet
extern thread_local bool t_ours;   // set while LuzHook or a plugin is the caller: the tracer skips those calls
int cellsOf(const char* type);     // cells a parameter or return type takes

// overlay.cpp
void overlayStart();
void overlaySnapshot();    // the next overlay frame drawn is saved as LuzOverlay.png
void overlayBeginFrame();  // script thread, before scripts run
void overlayToasts();      // script thread: adds the notifications still showing to this frame
void overlayEndFrame();    // script thread, after: publishes the frame's draw list
HWND overlayGameWindow();  // the game's window the overlay lies on, or null
// drawText, monospaced when MONO (every character one cell: overlayMonoAdvance), for the console.
void overlayText(const std::string& utf8, float x, float y, float size, uint32_t rgba, int align, bool mono);
// One monospaced cell's width at SIZE, as a fraction of a W x H client area.
float overlayMonoAdvance(float size, int w, int h);

// input.cpp
void inputStart();         // after MH_Initialize
bool keyDownRaw(int vk);   // never blocked
WORD padButtonsRaw();      // XINPUT_GAMEPAD_* of every pad (XInput and the layer's SDL 3), never blocked
uint8_t padTriggersRaw();  // bit 0 left, bit 1 right trigger pressed
void inputEndFrame();
void inputKeySourceForTest(SHORT(WINAPI* fn)(int));  // tests only: stands in for the original GetAsyncKeyState
bool cursorRaw(POINT* screen);  // where the mouse really is (never frozen by LH_BLOCK_MOUSE)
int wheelTaken();               // wheel notches (120 a notch, + away from you) while LH_BLOCK_MOUSE, since the last call

int nativeLastFault();             // the exception code of the last nativeCall, 0 when it returned
uint64_t* nativeCallUncounted(); // nativeCall for the console: no fault cutoff, its faults don't count

// tracked.cpp: deletes the entities MODULE asked to have cleaned up (entityTrack); script thread. How many.
size_t entitiesRemoveOf(HMODULE module);

// console.cpp
void consoleStart();
bool consoleOpen();
void consoleToggle();
void consoleKey(int vk);   // a key went down while the console is open
void consolePrint(const std::string& line);
// Cells as the types say (a parameter letter string, or a return type); raw hex when the cells don't fit.
std::string formatCells(const char* types, const uint64_t* cells, int count);
std::vector<std::string> consoleTokens(const std::string& line);
// The text from line L0, column C0 to line L1, column C1 (columns are characters), lines joined by CR LF.
std::string consoleSelectionText(const std::vector<std::string>& lines, int l0, int c0, int l1, int c1);
// Argument cells for a native's parameter letters from args[first..]. Words that need the game
// (me, veh, here, $1, &0) go through lookup, which fills up to two cells or returns false.
bool consoleArgs(const char* params, const std::vector<std::string>& args, size_t first,
                 const std::function<bool(const std::string& word, char type, uint64_t out[2])>& lookup,
                 std::vector<uint64_t>& cells, std::string& error);

// crash.cpp: crash reports in mods\Luz\crash (what Luz shows at the next start through getLastCrash)
void crashBegin(const std::wstring& home);           // DllMain, before LuzHook.log is begun: keeps an unreported crash's log
void crashStart(std::wstring (*pluginList)());       // once the plugins are loaded: the unhandled-exception filter
void crashTick();                                    // script thread, every 10 s: the filter first again, breadcrumbs.txt
void crashEnd();                                     // a clean exit
void crashNote(uint64_t id);                         // a plugin calls a native (in the script crashScript named)
void crashScript(HMODULE module);                    // this plugin's script runs now (null: none)
void crashReportForTest(EXCEPTION_POINTERS* ep);

// saves.cpp: save-game backups in mods\Luz\saves
void savesBegin(const std::wstring& home);  // DllMain: a restore asked for, then a backup if the saves changed
void savesBeforeRisk(const char* what);     // script thread: a backup before a risky command (at most every 2 min)

// patterns.cpp: engine functions and globals that are not natives, found by byte pattern (none by fixed address)
enum EnginePattern { P_PIN, P_UNPIN, P_SCRIPT_CALL, P_NEWOBJ, P_YOUNG_SPACE, P_OLD_SPACE, P_COUNT };
struct PatternResult {
    const char* name;
    uint8_t* at;  // the function or global; null unless the pattern matched exactly once
    int matches;  // in the image's executable sections (at most 16 counted)
};
void patternsResolve(uint8_t* base);  // searches the image at BASE; logs each result
const PatternResult& pattern(EnginePattern p);
// "" when every pattern in NEED resolved, else a line saying which did not (the feature is off).
std::string patternNeed(std::initializer_list<EnginePattern> need);

// spawn.cpp: the game's TLS slot, found rather than assumed (it differs between VIctory runs and darner)
void lhDiscardEntity(struct Entity e); // deletes it, or (not this script's) hides it and hands it back
void lhSpawnAbandonOf(HMODULE module);  // that plugin's pending spawns: deleted once they finish
uint64_t lhScriptProgram();  // the calling script program, or 0
uint8_t* lhGameBlock();      // the game's TLS block for this thread, or null

// trace.cpp: each returns a line for the console
std::string traceNatives(const std::string& pattern);  // a NAME, a NAME_PREFIX*, or 0x<id>
std::string traceCountStart(int seconds);
std::string traceFindStart(const std::vector<std::string>& values);  // log calls passing or returning a value
std::string traceStop();
std::string traceStatus();
void traceTick();          // script thread: ends a count when its time is up

// flow.cpp: the console's "flow" command (story flow runner and controller: status, nodes, post a node event,
// stop/start, the game's flow jump)
std::vector<std::pair<std::string, bool>> flowCommand(const std::vector<std::string>& t);
std::string storyCash();
// cash.cpp: the cash set to exactly AMOUNT; "" done, "searching" (call again later), or why not.
std::string consoleSetCash(long long amount);
// snap.cpp: the console's "snap" and "diff" (before / after: every named getter and chosen memory, what changed)
std::vector<std::pair<std::string, bool>> snapCommand(const std::vector<std::string>& t,
                                                      bool (*entityOf)(const std::string&, uint64_t&));
std::vector<std::string> snapGettersForTest();   // script fiber: runs the "playercash" story cheat; "" or why not
void flowTick();           // script thread: reports a flow jump's outcome when the controller is no longer busy
