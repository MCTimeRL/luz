// LuzHook SDK: typed native invocation, lh::invoke<R>(id, args...), used by natives.h.
//
// Two ways to reach the hook, the same calls either way:
//  - linked against LuzHook.lib (the default): nativeInit / nativePush64 / nativeCall are imports.
//  - LUZHOOK_RUNTIME defined (Luz's plugins): through lh::g_native, pointers the plugin looked up at run time in the
//    loaded LuzHook.dll, so it links nothing and stays loaded (doing nothing) where the hook lacks an export.
//    Set lh::g_native once before the first native is called (only from a script fiber).
#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>

#ifdef LUZHOOK_RUNTIME
#include "types.h"
#else
#include "main.h"
#endif

namespace lh {

#ifdef LUZHOOK_RUNTIME
struct NativeFns {
    void (*init)(uint64_t id) = nullptr;
    void (*push)(uint64_t cell) = nullptr;
    uint64_t* (*call)() = nullptr;
    bool ready() const { return init && push && call; }
};
inline NativeFns g_native;
inline void nativeInit_(uint64_t id) { g_native.init(id); }
inline void nativePush_(uint64_t c) { g_native.push(c); }
inline uint64_t* nativeCall_() { return g_native.call(); }
#else
inline void nativeInit_(uint64_t id) { ::nativeInit(id); }
inline void nativePush_(uint64_t c) { ::nativePush64(c); }
inline uint64_t* nativeCall_() { return ::nativeCall(); }
#endif

template <typename T>
inline void push(const T& v) {
    static_assert(sizeof(T) <= 16, "an argument is one or two cells");
    if constexpr (std::is_same_v<T, bool>) {
        nativePush_(v ? 1 : 0);
    } else if constexpr (sizeof(T) <= 8) {
        uint64_t c = 0;
        std::memcpy(&c, &v, sizeof(T));
        nativePush_(c);
    } else {
        uint64_t c[2] = {0, 0};
        std::memcpy(c, &v, sizeof(T));
        nativePush_(c[0]);
        nativePush_(c[1]);
    }
}

template <typename R, typename... A>
inline R invoke(uint64_t id, A... args) {
    nativeInit_(id);
    (push(args), ...);
    uint64_t* ret = nativeCall_();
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

}  // namespace lh
