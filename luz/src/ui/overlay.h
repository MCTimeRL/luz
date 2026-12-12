// Luz's own window over the game: a click-through, topmost window whose content is a DirectComposition visual,
// drawn with Direct2D on the GPU, on a thread of its own.
//
// LuzHook draws its overlay on the CPU into a layered window; this draws with effects (blur, colour), any font
// and at the display's refresh rate, and needs nothing from the hook, so it works the same under any host.
#pragma once
#include <windows.h>

#include <d2d1_1.h>
#include <dwrite_1.h>

namespace luz::ui {

// What the painter gets to draw with. Valid only on the render thread, until the next onDeviceLost.
struct Glass {
    float x = 0, y = 0, w = 0, h = 0, radius = 0, strength = 0;
};
bool updateGlass(HWND hwnd, const Glass& bounds);
void closeGlass();

struct Gfx {
    ID2D1Factory1* d2d = nullptr;
    ID2D1DeviceContext* dc = nullptr;
    IDWriteFactory1* dw = nullptr;
    Glass glass{};
};

class Painter {
public:
    virtual ~Painter() = default;
    // Whether there is anything to show (open, or still fading out). Any thread.
    virtual bool active() = 0;
    // Draws one frame into Gfx.dc, already in BeginDraw and cleared. W, H: the game's client area in pixels; the
    // window covers its right part from X0 (dc has a transform, so draw in client coordinates). T: seconds since an
    // arbitrary start.
    virtual void paint(Gfx& g, float w, float h, double t) = 0;
    // The device was lost: release everything made with it. The next paint gets a new one.
    virtual void onDeviceLost() = 0;
    // Every pass of the render thread, shown or not (about ten a second while hidden), before paint. T as in paint.
    virtual void tick(double t) { (void)t; }
    // The game's window closed: the game is ending normally. Render thread.
    virtual void onGameClosed() {}
    // The render thread is about to end (Luz is being unloaded). Render thread.
    virtual void onStop() {}
};

// Starts the render thread. X0: the part of the game's width the window starts at (0.45: the right 55%).
//
// The thread holds a reference to this module (the one that has start's code), so the module stays loaded while it
// runs, and ends with FreeLibraryAndExitThread: whoever unloads Luz only has to call requestStop() first. It is
// never waited for in DllMain, where it couldn't end (its exit needs the loader lock).
bool start(Painter* painter, float x0);
// Asks the render thread to close its window, release the GPU and end. Any thread; returns at once.
void requestStop();
// Wakes the render thread at once (after the painter became active).
void wake();

}  // namespace luz::ui
