// The front visual is the Direct2D swap chain. Only the card's rounded rectangle samples the
// system backdrop via the other (non-topmost) composition target. Never read or copy the screen.
#include "ui/overlay.h"
#include <dwmapi.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <windows.ui.composition.interop.h>
#include <DispatcherQueue.h>

namespace luz::ui {
namespace {
using namespace winrt;
namespace comp = winrt::Windows::UI::Composition;
namespace desktop = ABI::Windows::UI::Composition::Desktop;
struct Backdrop {
    winrt::Windows::System::DispatcherQueueController queue{nullptr};
    comp::Compositor composer{nullptr};
    comp::Desktop::DesktopWindowTarget target{nullptr};
    comp::SpriteVisual panel{nullptr};
    comp::CompositionRoundedRectangleGeometry shape{nullptr};
    bool failed = false;
    Glass last{};
    void init(HWND hwnd) {
        BOOL enabled = TRUE;
        check_hresult(DwmSetWindowAttribute(hwnd, 17 /* DWMWA_USE_HOSTBACKDROPBRUSH */, &enabled, sizeof(enabled)));
        if (!winrt::Windows::System::DispatcherQueue::GetForCurrentThread()) {
            DispatcherQueueOptions options{sizeof(DispatcherQueueOptions), DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE};
            check_hresult(CreateDispatcherQueueController(
                options, reinterpret_cast<ABI::Windows::System::IDispatcherQueueController **>(put_abi(queue))));
        }
        composer = comp::Compositor();
        auto interop = composer.as<desktop::ICompositorDesktopInterop>();
        check_hresult(interop->CreateDesktopWindowTarget(
            hwnd, FALSE, reinterpret_cast<desktop::IDesktopWindowTarget **>(put_abi(target))));
        panel = composer.CreateSpriteVisual();
        shape = composer.CreateRoundedRectangleGeometry();
        panel.Clip(composer.CreateGeometricClip(shape));
        panel.Brush(composer.CreateHostBackdropBrush());
        target.Root(panel);
    }
};
Backdrop glass;
} // namespace

bool updateGlass(HWND hwnd, const Glass &b) {
    auto &a = glass.last;
    if (glass.failed || (!glass.panel && b.strength <= 0)) return false;
    if (a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h && a.radius == b.radius && a.strength == b.strength)
        return true;
    try {
        if (!glass.panel) glass.init(hwnd);
        glass.shape.Size({b.w, b.h});
        glass.shape.CornerRadius({b.radius, b.radius});
        glass.panel.Size({b.w, b.h});
        glass.panel.Offset({b.x, b.y, 0});
        glass.panel.Opacity(b.strength);
        a = b;
    } catch (...) {
        closeGlass();
        glass.failed = true; // Keep ordinary alpha blending on unsupported systems.
    }
    return bool(glass.panel);
}

void closeGlass() {
    try {
        if (glass.target) glass.target.Root(nullptr);
        if (glass.composer) glass.composer.Close();
        if (glass.queue) glass.queue.ShutdownQueueAsync();
    } catch (...) {
    }
    glass = {};
}
} // namespace luz::ui
