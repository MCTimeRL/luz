// LuzHook as the host of Luz's plugins: its exports, looked up at run time in the loaded LuzHook.dll.
//
// Nothing is linked against LuzHook.lib: a plugin loaded where LuzHook is missing, or lacks a basic export, stays
// loaded and does nothing instead of failing to load. Signatures follow ../sdk/inc/main.h.
#pragma once
#include <windows.h>

#include <cstdint>

namespace luz::hook {

using KeyboardHandler = void (*)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt,
                                 BOOL wasDownBefore, BOOL isUpNow);

constexpr uint32_t kBlockKeyboard = 1;  // LH_BLOCK_KEYBOARD
constexpr uint32_t kBlockPadNav = 2;    // LH_BLOCK_PAD_NAV

struct Api {
    void (*scriptRegister)(HMODULE, void (*)());
    void (*scriptUnregister)(HMODULE);
    void (*scriptWait)(DWORD);
    void (*keyboardHandlerRegister)(KeyboardHandler);
    void (*keyboardHandlerUnregister)(KeyboardHandler);
    void (*blockGameInput)(uint32_t);
    void (*drawRect)(float, float, float, float, uint32_t);
    void (*drawText)(const char*, float, float, float, uint32_t, int);
    void (*showNotification)(const char*);
    void (*logLine)(const char*);
    uint32_t (*getHookVersion)();

    BOOL (*nativeExists)(uint64_t);
    void (*nativeInit)(uint64_t);
    void (*nativePush64)(uint64_t);
    uint64_t* (*nativeCall)();
    BOOL (*addStoryCash)();          // the story cheat "playercash"
    void (*blockGameKey)(int);
    void (*pluginsReload)();         // every plugin, at the end of this tick
    BOOL (*isDevMode)();             // settings\LuzHook.ini dev=1: the console (`) is on
};

// The exports of the LuzHook.dll in this process. Null when it isn't loaded or lacks an export; the missing export's
// name goes into MISSING then.
const Api* bind(const char** missing);

// Sample the clock on the script fiber only.
void updateClock(const Api& api, bool manager);

// "LuzHook.dll": the file Luz lists as its host, locked. It is in mods\, the plugins in mods\Luz\.
constexpr const wchar_t* kHostFile = L"LuzHook.dll";
constexpr const wchar_t* kHostName = L"LuzHook";

}  // namespace luz::hook
