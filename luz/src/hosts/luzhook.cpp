#include "hosts/luzhook.h"

#include <type_traits>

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
    get(api.nativeInit, "nativeInit");
    get(api.nativePush64, "nativePush64");
    get(api.nativeCall, "nativeCall");
    get(api.addStoryCash, "addStoryCash");
    get(api.blockGameKey, "blockGameKey");
    get(api.pluginsReload, "pluginsReload");
    get(api.isDevMode, "isDevMode");
    return ok ? &api : nullptr;
}

}  // namespace luz::hook
