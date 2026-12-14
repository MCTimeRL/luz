// LuzMenu.asi: the Luz family's trainer, a LuzHook plugin (mods\Luz\LuzMenu.asi). F2 opens a Luz card with the game's features; its
// script fiber applies them (src/menu/game.cpp), luzui's render thread draws the card (src/menu/menu.cpp).
//
// Like Luz, it links nothing from LuzHook: the exports, natives included, are looked up at run time.
#include <windows.h>

#include <memory>
#include <string>

#include "hosts/luzhook.h"
#include "menu/game.h"
#include "menu/menu.h"
#include "nativecaller.h"
#include "ui/overlay.h"

namespace {

const luz::hook::Api* g_vh;
HMODULE g_module;
luz::menu::Shared g_shared;
std::unique_ptr<luz::menu::MenuScreen> g_screen;
DWORD g_fls = FLS_OUT_OF_INDEXES;
int g_heldVk;  // the navigation key held down, 0 none

// The menu's keys, kept from the game while the card is open (LuzHook's blockGameKey).
constexpr int kMenuKeys[] = {VK_NUMPAD8, VK_NUMPAD2, VK_NUMPAD4, VK_NUMPAD6, VK_NUMPAD5, VK_NUMPAD0, VK_NUMPAD7,
                             VK_NUMPAD9, VK_UP,      VK_DOWN,    VK_LEFT,    VK_RIGHT,   VK_RETURN,  VK_BACK,
                             VK_PRIOR,   VK_NEXT,    VK_DELETE,  VK_DECIMAL, VK_ESCAPE,  '0',        '1',
                             '2',        '3',        '4',        '5',        '6',        '7',        '8',
                             '9',        VK_OEM_PERIOD, VK_OEM_COMMA};

std::wstring modulePath() {
    wchar_t p[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_module, p, MAX_PATH);
    return std::wstring(p, n);
}

// LuzHook deletes a plugin's script fibers before it frees the plugin: the fiber's FLS value going away is the sign
// to end the render thread, which then lets go of the module itself (as in Luz).
void WINAPI onScriptGone(void* value) {
    if (value) luz::ui::requestStop();
}

void waitMs(unsigned ms) { g_vh->scriptWait(ms); }
int addCash() { return g_vh->addStoryCash ? g_vh->addStoryCash() : 0; }
int setCash(long long amount) { return g_vh->setStoryCash(amount); }
bool spawnCar(uint64_t key, float x, float y, float z, float heading, uint64_t out[2]) {
    luz::hook::HookEntity e{};
    if (!g_vh->spawnVehicle(key, {x, y, z, 0}, heading, &e)) return false;
    out[0] = e.a;
    out[1] = e.b;
    return true;
}
void logLine(const char* s) { g_vh->logLine(s); }

void scriptMain() {
    if (g_fls != FLS_OUT_OF_INDEXES) FlsSetValue(g_fls, reinterpret_cast<void*>(1));
    if (!luz::ui::start(g_screen.get(), 0.45f)) g_vh->logLine("LuzMenu: could not start its renderer");
    luz::menu::GameHost host;
    host.wait = waitMs;
    host.addStoryCash = g_vh->addStoryCash ? addCash : nullptr;
    host.setStoryCash = g_vh->setStoryCash ? setCash : nullptr;
    host.spawnVehicle = g_vh->spawnVehicle ? spawnCar : nullptr;
    host.log = logLine;
    host.nativeExists = g_vh->nativeExists;
    g_vh->logLine(lh::g_native.ready() ? "LuzMenu: ready" : "LuzMenu: ready, but this LuzHook has no native exports");
    for (;;) {
        luz::hook::updateClock(*g_vh, false);
        if (g_screen->open()) {
            g_vh->blockGameInput(luz::hook::kBlockPadNav);
            if (g_vh->blockGameKey)
                for (int k : kMenuKeys) g_vh->blockGameKey(k);
        }
        luz::menu::gameTick(g_shared, host);
        g_vh->scriptWait(0);
    }
}

// The navigation key VK is, or Key::Open for none.
luz::menu::Key navKey(int vk) {
    using luz::menu::Key;
    switch (vk) {
    case VK_NUMPAD8: case VK_UP: case VK_GAMEPAD_DPAD_UP: return Key::Up;
    case VK_NUMPAD2: case VK_DOWN: case VK_GAMEPAD_DPAD_DOWN: return Key::Down;
    case VK_NUMPAD4: case VK_LEFT: case VK_GAMEPAD_DPAD_LEFT: return Key::Left;
    case VK_NUMPAD6: case VK_RIGHT: case VK_GAMEPAD_DPAD_RIGHT: return Key::Right;
    default: return Key::Open;
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (!g_screen) return;
    using luz::menu::Key;
    const int vk = static_cast<int>(key);
    // Held navigation keys: LuzHook reports each change once, so the card repeats them (MenuScreen::hold).
    if (const Key nav = navKey(vk); nav != Key::Open) {
        if (isUpNow) {
            if (g_heldVk == vk) g_heldVk = 0, g_screen->hold(Key::Open);
            return;
        }
        if (wasDownBefore) return;  // a repeat, should a hook send them: the card makes its own
        if (g_screen->open() && !g_screen->capturing()) {
            g_heldVk = vk;
            g_screen->hold(nav);
        }
    }
    if (isUpNow) return;
    if (g_screen->capturing()) {  // binding a key: the next one down is it
        if (!wasDownBefore) g_screen->key(Key::Capture, vk);
        return;
    }
    if (vk == g_screen->openKey()) {
        if (!wasDownBefore) g_screen->key(Key::Open);
        return;
    }
    if (!g_screen->open()) return;
    // Typing a value: the digits of the main row, '.' and ','; Backspace takes one back, Esc drops it.
    if ((vk >= '0' && vk <= '9') || vk == VK_OEM_PERIOD || vk == VK_OEM_COMMA) {
        g_screen->key(Key::Char, vk == VK_OEM_PERIOD ? '.' : vk == VK_OEM_COMMA ? ',' : vk);
        return;
    }
    if (g_screen->typing()) {
        if (vk == VK_BACK) return g_screen->key(Key::Erase);
        if (vk == VK_ESCAPE || vk == VK_NUMPAD0 || vk == VK_GAMEPAD_B) {
            if (!wasDownBefore) g_screen->key(Key::Cancel);
            return;
        }
    }
    switch (vk) {
    case VK_DELETE:
    case VK_DECIMAL:
    case VK_GAMEPAD_X:
        if (!wasDownBefore) g_screen->key(Key::Default);
        break;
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
        if (!wasDownBefore) g_screen->key(Key::Select);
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

// S15: Optional runtime exports so LuzLink's smartphone app ("LuzMenu" tile / portal) can toggle LuzMenu (F2)
// without creating a hard link dependency. Thread-safe (MenuScreen::key / open are atomic/locked).
extern "C" __declspec(dllexport) BOOL luzMenuIsOpen() {
    return (g_screen && g_screen->open()) ? TRUE : FALSE;
}

extern "C" __declspec(dllexport) void luzMenuToggle() {
    if (g_screen) g_screen->key(luz::menu::Key::Open);
}

extern "C" __declspec(dllexport) void luzMenuSetOpen(BOOL open) {
    if (!g_screen) return;
    const bool want = open != FALSE;
    if (g_screen->open() != want) g_screen->key(luz::menu::Key::Open);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        const char* missing = nullptr;
        g_vh = luz::hook::bind(&missing);
        if (!g_vh) {
            OutputDebugStringA((std::string("LuzMenu: no LuzHook export ") + (missing ? missing : "?") + "; off\n").c_str());
            return TRUE;
        }
        lh::g_native = {g_vh->nativeInit, g_vh->nativePush64, g_vh->nativeCall};
        std::wstring path = modulePath();  // LuzHook answers with mods\Luz, not its copy in %TEMP%
        wchar_t version[32] = L"";
        if (g_vh->getHookVersion) {
            uint32_t v = g_vh->getHookVersion();
            swprintf_s(version, L"%u.%u.%u", (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
        }
        g_screen = std::make_unique<luz::menu::MenuScreen>(path.substr(0, path.find_last_of(L'\\')), luz::hook::kHostName,
                                                           version, &g_shared);
        g_fls = FlsAlloc(onScriptGone);
        g_vh->scriptRegister(module, scriptMain);
        g_vh->keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_fls != FLS_OUT_OF_INDEXES) FlsFree(g_fls);
        if (!reserved) g_screen.reset();
        else (void)g_screen.release();  // the process ends: leave the GPU objects to it
    }
    return TRUE;
}
