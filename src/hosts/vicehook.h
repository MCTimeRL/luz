// ViceHook as Luz's host: its exports, looked up at run time in the loaded ViceHook.dll.
//
// Nothing is linked against ViceHook.lib, so Luz builds without ViceHook's SDK, loads under any ViceHook that has
// the basic exports, and uses newer ones (per-plugin load and unload, once ViceHook has them) only where they are.
// Signatures follow ViceHook's sdk/inc/main.h.
#pragma once
#include <windows.h>

#include <cstdint>

namespace luz::vh {

using KeyboardHandler = void (*)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt,
                                 BOOL wasDownBefore, BOOL isUpNow);

constexpr uint32_t kBlockKeyboard = 1;  // VH_BLOCK_KEYBOARD
constexpr uint32_t kBlockPadNav = 2;    // VH_BLOCK_PAD_NAV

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

    // Optional: null under a ViceHook without them.
    void (*nativeInit)(uint64_t);
    void (*nativePush64)(uint64_t);
    uint64_t* (*nativeCall)();
    BOOL (*addStoryCash)();          // the story cheat "playercash", newer than 0.4.0
    void (*blockGameKey)(int);       // since 0.7.0
};

// The exports of the ViceHook.dll in this process. Null when it isn't loaded or lacks a basic export; the missing
// export's name goes into MISSING then.
const Api* bind(const char** missing);

// "ViceHook.dll": the file Luz lists as its host, locked.
constexpr const wchar_t* kHostFile = L"ViceHook.dll";

}  // namespace luz::vh
