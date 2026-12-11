// LuzMenu's stand-in for ViceHook's sdk/inc/nativecaller.h: the same vh::invoke, so ViceHook's natives.h works
// unchanged, but on top of ViceHook's native exports looked up at run time (src/hosts/vicehook.h) instead of
// ViceHook.lib. Set vh::g_native once before the first native is called (only from a script fiber).
#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "types.h"

namespace vh {

struct NativeFns {
    void (*init)(uint64_t id) = nullptr;
    void (*push)(uint64_t cell) = nullptr;
    uint64_t* (*call)() = nullptr;
    bool ready() const { return init && push && call; }
};
inline NativeFns g_native;

template <typename T>
inline void push(const T& v) {
    static_assert(sizeof(T) <= 16, "an argument is one or two cells");
    if constexpr (std::is_same_v<T, bool>) {
        g_native.push(v ? 1 : 0);
    } else if constexpr (sizeof(T) <= 8) {
        uint64_t c = 0;
        std::memcpy(&c, &v, sizeof(T));
        g_native.push(c);
    } else {
        uint64_t c[2] = {0, 0};
        std::memcpy(c, &v, sizeof(T));
        g_native.push(c[0]);
        g_native.push(c[1]);
    }
}

template <typename R, typename... A>
inline R invoke(uint64_t id, A... args) {
    g_native.init(id);
    (push(args), ...);
    uint64_t* ret = g_native.call();
    if constexpr (!std::is_void_v<R>) {
        R out{};
        if constexpr (std::is_same_v<R, bool>) {
            out = (ret[0] & 0xFF) != 0;
        } else {
            std::memcpy(&out, ret, sizeof(R));
        }
        return out;
    }
}

}  // namespace vh
