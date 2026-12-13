#include "hosts/luzhook.h"

#include <type_traits>
#include "ui/feed.h"

namespace luz::hook {

const Api* bind(const char** missing) {
    static Api api;
    HMODULE m = GetModuleHandleW(kHostFile);
    if (!m) {
        if (missing) *missing = "LuzHook.dll";
        return nullptr;
    }
    bool ok = true;
    auto get = [&](auto& fn, const char* name) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(GetProcAddress(m, name));
        if (!fn && ok) {
            ok = false;
            if (missing) *missing = name;
        }
    };
    get(api.scriptRegister, "scriptRegister");
    get(api.scriptUnregister, "scriptUnregister");
    get(api.scriptWait, "scriptWait");
    get(api.keyboardHandlerRegister, "keyboardHandlerRegister");
    get(api.keyboardHandlerUnregister, "keyboardHandlerUnregister");
    get(api.blockGameInput, "blockGameInput");
    get(api.drawRect, "drawRect");
    get(api.drawText, "drawText");
    get(api.showNotification, "showNotification");
    get(api.logLine, "logLine");
    get(api.getHookVersion, "getHookVersion");
    api.nativeExists = reinterpret_cast<decltype(api.nativeExists)>(GetProcAddress(m, "nativeExists"));
    get(api.nativeInit, "nativeInit");
    get(api.nativePush64, "nativePush64");
    get(api.nativeCall, "nativeCall");
    get(api.addStoryCash, "addStoryCash");
    get(api.blockGameKey, "blockGameKey");
    get(api.pluginsReload, "pluginsReload");
    get(api.isDevMode, "isDevMode");
    api.setStoryCash = reinterpret_cast<decltype(api.setStoryCash)>(GetProcAddress(m, "setStoryCash"));
    api.spawnVehicle = reinterpret_cast<decltype(api.spawnVehicle)>(GetProcAddress(m, "spawnVehicle"));
    api.getHookVersionString = reinterpret_cast<decltype(api.getHookVersionString)>(GetProcAddress(m, "getHookVersionString"));
    return ok ? &api : nullptr;
}

void updateClock(const Api& api, bool manager) {
    constexpr uint64_t clockHours = 0x3D4E6E6637D30DF7ull;  // GET_CLOCK_HOURS
    static ULONGLONG next = 0;
    const auto now = GetTickCount64();
    if (now < next) return;
    next = now + 1000;
    auto& f = ui::feed();
    if (!manager && f.managers) return;
    int hour = -1;
    if (api.nativeExists && api.nativeExists(clockHours)) {
        api.nativeInit(clockHours);
        if (auto* result = api.nativeCall()) hour = static_cast<int>(*result);
    }
    InterlockedExchange(&f.hour, hour >= 0 && hour < 24 ? hour : -1);
}

}  // namespace luz::hook
