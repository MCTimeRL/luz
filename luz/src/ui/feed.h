// Process-local notification journal owned by the hook. No STL objects or callbacks cross a DLL boundary.
#pragma once
#include <windows.h>
#include "notice.h"
#include <cwchar>

namespace luz::ui {
enum class Icon {
    Player,
    Car,
    Place,
    World,
    Weather,
    Clock,
    Camera,
    Profile,
    Mods,
    Settings,
    Star,
    Health,
    Cash,
    Conflict,
    System,
    Hud,
    History,
    Undo,
    Check,
    Plus,
    Pin,
    Play,
    Update
};
struct Entry {
    unsigned seq = 0;
    ULONGLONG stamp = 0;
    Tone tone{};
    Icon icon{};
    bool popup = false;
    wchar_t when[6]{};
    wchar_t source[96]{}, message[384]{};
};
struct Feed {
    SRWLOCK lock = SRWLOCK_INIT;
    static constexpr unsigned capacity = 32;
    Entry entries[capacity]{};
    unsigned serial = 0;
    volatile LONG managers = 0, menus = 0, greeted = 0, card = 0, hour = -1;
    volatile LONG reservedHeight = 0;
    void post(const wchar_t *name, const wchar_t *text, Tone tone, Icon icon, bool popup = true) {
        Entry e;
        e.stamp = GetTickCount64();
        SYSTEMTIME local{};
        GetLocalTime(&local);
        swprintf_s(e.when, L"%02u:%02u", unsigned(local.wHour), unsigned(local.wMinute));
        e.tone = tone;
        e.icon = icon;
        e.popup = popup;
        wcsncpy_s(e.source, name, _TRUNCATE);
        wcsncpy_s(e.message, text, _TRUNCATE);
        AcquireSRWLockExclusive(&lock);
        e.seq = ++serial;
        entries[(serial - 1) % capacity] = e;
        ReleaseSRWLockExclusive(&lock);
    }
};
inline Feed &feed() {
    using GetFeed = Feed *(*)();
    static auto fn = reinterpret_cast<GetFeed>(GetProcAddress(GetModuleHandleW(L"LuzHook.dll"), "luzUiFeedV1"));
    static Feed local;
    return fn ? *fn() : local;
}
} // namespace luz::ui
