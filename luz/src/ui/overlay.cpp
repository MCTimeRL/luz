#include "ui/overlay.h"

#include <d3d11.h>
#include <dcomp.h>
#include <roapi.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <atomic>

using Microsoft::WRL::ComPtr;

namespace luz::ui {
namespace {

Painter* g_painter;
float g_x0;
HANDLE g_wake;
HMODULE g_self;
bool g_started;
std::atomic<bool> g_quit;
const wchar_t* kClass = L"LuzOverlay";

struct Device {
    ComPtr<ID3D11Device> d3d;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID2D1Device> d2dDevice;
    ComPtr<ID2D1DeviceContext> dc;
    ComPtr<ID2D1Bitmap1> target;
    ComPtr<IDCompositionDevice> dcomp;
    ComPtr<IDCompositionTarget> dtarget;
    ComPtr<IDCompositionVisual> visual;
    UINT w = 0, h = 0;
};

ComPtr<ID2D1Factory1> g_d2d;
ComPtr<IDWriteFactory1> g_dw;

struct Find {
    DWORD pid;
    HWND self, best;
    LONG area;
};

BOOL CALLBACK findOne(HWND w, LPARAM p) {
    auto* f = reinterpret_cast<Find*>(p);
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != f->pid || w == f->self || !IsWindowVisible(w)) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
    if (ex & (WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW)) return TRUE;  // overlays (LuzHook's, ours), tool windows
    RECT r;
    GetClientRect(w, &r);
    LONG area = (r.right - r.left) * (r.bottom - r.top);
    if (area > f->area) {
        f->area = area;
        f->best = w;
    }
    return TRUE;
}

// The game's window: the largest visible top-level window of this process that is no overlay.
HWND findGame(HWND self) {
    Find f{GetCurrentProcessId(), self, nullptr, 0};
    EnumWindows(findOne, reinterpret_cast<LPARAM>(&f));
    return f.best;
}

bool bindTarget(Device& d) {
    ComPtr<IDXGISurface> surface;
    if (FAILED(d.swap->GetBuffer(0, IID_PPV_ARGS(&surface)))) return false;
    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    return SUCCEEDED(d.dc->CreateBitmapFromDxgiSurface(surface.Get(), &props, &d.target));
}

bool create(Device& d, HWND hwnd, UINT w, UINT h) {
    d = Device{};
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                                        D3D_FEATURE_LEVEL_10_0};
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
                                   ARRAYSIZE(levels), D3D11_SDK_VERSION, &d.d3d, nullptr, nullptr);
    if (FAILED(hr))
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
                               ARRAYSIZE(levels), D3D11_SDK_VERSION, &d.d3d, nullptr, nullptr);
    if (FAILED(hr)) return false;
    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIFactory2> factory;
    if (FAILED(d.d3d.As(&dxgi)) || FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))) return false;

    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = w;
    desc.Height = h;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    if (FAILED(factory->CreateSwapChainForComposition(d.d3d.Get(), &desc, nullptr, &d.swap))) return false;

    if (FAILED(g_d2d->CreateDevice(dxgi.Get(), &d.d2dDevice)) ||
        FAILED(d.d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d.dc)))
        return false;
    d.dc->SetDpi(96, 96);
    if (!bindTarget(d)) return false;

    if (FAILED(DCompositionCreateDevice(dxgi.Get(), IID_PPV_ARGS(&d.dcomp))) ||
        FAILED(d.dcomp->CreateTargetForHwnd(hwnd, TRUE, &d.dtarget)) || FAILED(d.dcomp->CreateVisual(&d.visual)) ||
        FAILED(d.visual->SetContent(d.swap.Get())) || FAILED(d.dtarget->SetRoot(d.visual.Get())) ||
        FAILED(d.dcomp->Commit()))
        return false;
    d.w = w;
    d.h = h;
    return true;
}

bool resize(Device& d, UINT w, UINT h) {
    d.dc->SetTarget(nullptr);
    d.target.Reset();
    if (FAILED(d.swap->ResizeBuffers(2, w, h, DXGI_FORMAT_UNKNOWN, 0))) return false;
    d.w = w;
    d.h = h;
    return bindTarget(d);
}

LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(w, m, wp, lp);
}

DWORD WINAPI run(void*) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    // The class belongs to this module: a reloaded Luz is another module and registers its own.
    HINSTANCE inst = g_self;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.lpszClassName = kClass;
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW |
                                    WS_EX_TOPMOST | WS_EX_NOREDIRECTIONBITMAP,
                                kClass, L"Luz", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
    if (!hwnd) FreeLibraryAndExitThread(g_self, 1);
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);

    const HRESULT com = RoInitialize(RO_INIT_MULTITHREADED);
    Device dev;
    bool haveDevice = false, shown = false;
    HWND game = nullptr;
    ULONGLONG lastFind = 0;
    LARGE_INTEGER freq, t0, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    while (!g_quit) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        ULONGLONG tick = GetTickCount64();
        if (game && !IsWindow(game)) {
            game = nullptr;
            if (!findGame(hwnd)) g_painter->onGameClosed();  // its last window is gone: the game is closing
        }
        if (!game || tick - lastFind > 2000) {
            game = findGame(hwnd);
            lastFind = tick;
        }
        QueryPerformanceCounter(&now);
        g_painter->tick(static_cast<double>(now.QuadPart - t0.QuadPart) / freq.QuadPart);
        bool show = g_painter->active() && game && !IsIconic(game) && GetForegroundWindow() == game;
        RECT client{};
        POINT origin{};
        if (show) {
            GetClientRect(game, &client);
            ClientToScreen(game, &origin);
            show = client.right > 64 && client.bottom > 64;
        }
        if (!show) {
            if (shown) {
                ShowWindow(hwnd, SW_HIDE);
                shown = false;
            }
            WaitForSingleObject(g_wake, 100);
            continue;
        }

        const UINT gw = static_cast<UINT>(client.right), gh = static_cast<UINT>(client.bottom);
        const UINT ox = static_cast<UINT>(gw * g_x0);
        const UINT w = gw - ox, h = gh;
        if (!haveDevice) {
            haveDevice = create(dev, hwnd, w, h);
            if (!haveDevice) {
                WaitForSingleObject(g_wake, 1000);
                continue;
            }
        } else if (dev.w != w || dev.h != h) {
            if (!resize(dev, w, h)) haveDevice = false;
        }
        if (!haveDevice) continue;
        SetWindowPos(hwnd, HWND_TOPMOST, origin.x + static_cast<int>(ox), origin.y, static_cast<int>(w),
                     static_cast<int>(h), SWP_NOACTIVATE | (shown ? 0 : SWP_SHOWWINDOW));
        shown = true;

        QueryPerformanceCounter(&now);
        double t = static_cast<double>(now.QuadPart - t0.QuadPart) / freq.QuadPart;
        Gfx g{g_d2d.Get(), dev.dc.Get(), g_dw.Get()};
        dev.dc->SetTarget(dev.target.Get());
        dev.dc->BeginDraw();
        dev.dc->Clear(D2D1::ColorF(0, 0, 0, 0));
        dev.dc->SetTransform(D2D1::Matrix3x2F::Translation(-static_cast<float>(ox), 0));
        g_painter->paint(g, static_cast<float>(gw), static_cast<float>(gh), t);
        dev.dc->SetTransform(D2D1::Matrix3x2F::Identity());
        HRESULT hr = dev.dc->EndDraw();
        g.glass.x -= ox;
        if (SUCCEEDED(com)) updateGlass(hwnd, g.glass);
        if (SUCCEEDED(hr)) hr = dev.swap->Present(1, 0);
        if (hr == D2DERR_RECREATE_TARGET || hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
            g_painter->onDeviceLost();
            dev = Device{};
            haveDevice = false;
        }
    }
    g_painter->onStop();
    g_painter->onDeviceLost();
    dev = Device{};
    closeGlass();
    DestroyWindow(hwnd);
    UnregisterClassW(kClass, inst);
    CloseHandle(g_wake);
    g_wake = nullptr;
    g_d2d.Reset();
    g_dw.Reset();
    if (SUCCEEDED(com)) RoUninitialize();
    FreeLibraryAndExitThread(g_self, 0);
}

}  // namespace

bool start(Painter* painter, float x0) {
    if (g_started) return true;
    D2D1_FACTORY_OPTIONS opts{};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts,
                                 reinterpret_cast<void**>(g_d2d.ReleaseAndGetAddressOf()))) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory1),
                                   reinterpret_cast<IUnknown**>(g_dw.ReleaseAndGetAddressOf()))))
        return false;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&run), &g_self))
        return false;
    g_painter = painter;
    g_x0 = x0;
    g_quit = false;
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE thread = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
    if (!thread) {
        FreeLibrary(g_self);
        return false;
    }
    CloseHandle(thread);
    g_started = true;
    return true;
}

void requestStop() {
    g_quit = true;
    if (HANDLE w = g_wake) SetEvent(w);
}

void wake() {
    if (HANDLE w = g_wake) SetEvent(w);
}

}  // namespace luz::ui
