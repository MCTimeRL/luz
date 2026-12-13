// Luz.asi: the in-game mod manager, a LuzHook plugin (mods\Luz\Luz.asi).
//
// F3 opens Luz (src/ui/screen.h): the mods beside Luz.asi, Num 5 switches one, Num 6 opens its settings (from its
// manifest, written to its settings file); Num 7 / 9 switch to profiles and Luz's own settings. Luz draws in a window and on a thread of its own (src/ui/overlay.h); from LuzHook it takes only
// the keys, the blocking of the game's input while open, and its script, whose end tells Luz it is being unloaded.
#include <windows.h>

#include <cstdio>
#include <memory>
#include <string>

#include "hosts/luzhook.h"
#include "ui/overlay.h"
#include "ui/screen.h"

namespace {

const luz::hook::Api* vh;
HMODULE g_module;
std::unique_ptr<luz::ui::Screen> g_screen;
DWORD g_fls = FLS_OUT_OF_INDEXES;

std::wstring modulePath() {
    wchar_t p[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_module, p, MAX_PATH);
    return std::wstring(p, n);
}

// LuzHook deletes a plugin's script fibers before it frees the plugin (src/core.cpp, reloadPlugins): the fiber's
// FLS value going away is Luz's sign to end its render thread, which then lets go of the module itself.
void WINAPI onScriptGone(void* value) {
    if (value) luz::ui::requestStop();
}

void scriptMain() {
    if (g_fls != FLS_OUT_OF_INDEXES) FlsSetValue(g_fls, reinterpret_cast<void*>(1));
    if (!luz::ui::start(g_screen.get(), 0.45f)) vh->logLine("Luz: could not start its renderer");
    vh->logLine("Luz: ready");
    for (;;) {
        luz::hook::updateClock(*vh, true);
        if (g_screen->open()) vh->blockGameInput(luz::hook::kBlockPadNav);
        vh->scriptWait(0);
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow || !g_screen) return;
    using luz::ui::Key;
    const int vk = static_cast<int>(key);
    if (g_screen->capturing()) {  // binding a key: the next one down is it
        if (!wasDownBefore) g_screen->key(Key::Capture, vk);
        return;
    }
    if (vk == g_screen->openKey()) {
        if (!wasDownBefore) g_screen->key(Key::Open);
        return;
    }
    if (vk == g_screen->profileKey()) {  // works with Luz closed too
        if (!wasDownBefore) g_screen->key(Key::NextProfile);
        return;
    }
    if (!g_screen->open()) return;
    switch (vk) {
    case VK_NUMPAD8:
    case VK_UP:
    case VK_GAMEPAD_DPAD_UP: g_screen->key(Key::Up); break;
    case VK_NUMPAD2:
    case VK_DOWN:
    case VK_GAMEPAD_DPAD_DOWN: g_screen->key(Key::Down); break;
    case VK_NUMPAD4:
    case VK_LEFT:
    case VK_GAMEPAD_DPAD_LEFT: g_screen->key(Key::Left); break;
    case VK_NUMPAD6:
    case VK_RIGHT:
    case VK_GAMEPAD_DPAD_RIGHT: g_screen->key(Key::Right); break;
    case VK_NUMPAD5:
    case VK_RETURN:
    case VK_GAMEPAD_A:
        if (!wasDownBefore) g_screen->key(Key::Switch);
        break;
    case VK_NUMPAD7:
    case VK_PRIOR:
    case VK_GAMEPAD_LEFT_SHOULDER:
        if (!wasDownBefore) g_screen->key(Key::TabPrev);
        break;
    case VK_NUMPAD9:
    case VK_NEXT:
    case VK_GAMEPAD_RIGHT_SHOULDER:
        if (!wasDownBefore) g_screen->key(Key::TabNext);
        break;
    case VK_DECIMAL:
    case VK_DELETE:
    case VK_GAMEPAD_X:
        if (!wasDownBefore) g_screen->key(Key::Delete);
        break;
    case VK_NUMPAD0:
    case VK_BACK:
    case VK_ESCAPE:
    case VK_GAMEPAD_B:
        if (!wasDownBefore) g_screen->key(Key::Back);
        break;
    default: break;
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        const char* missing = nullptr;
        vh = luz::hook::bind(&missing);
        if (!vh) {
            // Not under LuzHook (or one without an export Luz needs): stay loaded and do nothing.
            OutputDebugStringA((std::string("Luz: no LuzHook export ") + (missing ? missing : "?") + "; off\n").c_str());
            return TRUE;
        }
        // LuzHook answers GetModuleFileName with mods\Luz, not the copy in %TEMP% it loaded.
        std::wstring path = modulePath();
        size_t cut = path.find_last_of(L'\\');
        wchar_t version[48] = L"";
        if (vh->getHookVersionString) {
            char vbuf[48] = {};
            if (vh->getHookVersionString(vbuf, static_cast<int>(sizeof(vbuf))) > 0)
                MultiByteToWideChar(CP_UTF8, 0, vbuf, -1, version, static_cast<int>(std::size(version)));
        }
        if (!version[0] && vh->getHookVersion) {
            uint32_t v = vh->getHookVersion();
            swprintf_s(version, L"%u.%u.%u", (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
        }
        g_screen = std::make_unique<luz::ui::Screen>(path.substr(0, cut), luz::hook::kHostFile, path.substr(cut + 1),
                                                     luz::hook::kHostName, version);
        g_fls = FlsAlloc(onScriptGone);
        vh->scriptRegister(module, scriptMain);
        vh->keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        // Unloaded by the render thread's FreeLibraryAndExitThread (or the process ends): nothing left running.
        if (g_fls != FLS_OUT_OF_INDEXES) FlsFree(g_fls);
        if (!reserved) {
            g_screen.reset();
        } else if (g_screen) {
            g_screen->processExit();  // the game closes normally: no crash to offer undoing at the next start
            (void)g_screen.release();  // the process ends: leave the GPU objects to it
        }  // the process ends: leave the GPU objects to it
    }
    return TRUE;
}
