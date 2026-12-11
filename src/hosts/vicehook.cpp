#include "hosts/vicehook.h"

#include <type_traits>

namespace luz::vh {

const Api* bind(const char** missing) {
    static Api api;
    HMODULE m = GetModuleHandleW(kHostFile);
    if (!m) {
        if (missing) *missing = "ViceHook.dll";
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
    return ok ? &api : nullptr;
}

}  // namespace luz::vh
