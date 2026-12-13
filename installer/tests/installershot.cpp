// Renders the real LuzInstaller Direct2D GUI offscreen into PNGs (DE, EN, and HookRestart modal) for visual QA.
//   installershot.exe <out-prefix>
#include <windows.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dwrite_1.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cstdio>
#include <string>

#include "ui/renderer.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr UINT W = 940, H = 690;

bool savePng(ID2D1DeviceContext* dc, ID2D1Bitmap1* target, IWICImagingFactory* wic, const std::wstring& path) {
    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    ComPtr<ID2D1Bitmap1> cpu;
    if (FAILED(dc->CreateBitmap(D2D1::SizeU(W, H), nullptr, 0, &props, &cpu)) ||
        FAILED(cpu->CopyFromBitmap(nullptr, target, nullptr)))
        return false;
    D2D1_MAPPED_RECT map{};
    if (FAILED(cpu->Map(D2D1_MAP_OPTIONS_READ, &map))) return false;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> enc;
    ComPtr<IWICBitmapFrameEncode> frame;
    bool ok = SUCCEEDED(wic->CreateStream(&stream)) &&
              SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
              SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
              SUCCEEDED(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache)) &&
              SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
              SUCCEEDED(frame->SetSize(W, H));
    WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
    ok = ok && SUCCEEDED(frame->SetPixelFormat(&fmt)) &&
         SUCCEEDED(frame->WritePixels(H, map.pitch, map.pitch * H, map.bits)) && SUCCEEDED(frame->Commit()) &&
         SUCCEEDED(enc->Commit());
    cpu->Unmap();
    return ok;
}

luz::inst::ui::UiState makeSampleState(bool de) {
    using namespace luz;
    using namespace luz::inst;
    using namespace luz::inst::ui;

    UiState s;
    s.german = de;
    s.includePrerelease = true;
    s.catalogLoaded = true;
    s.liveGame.running = true;
    s.liveGame.pid = 4242;
    s.setup.vodkaExe = L"C:\\Users\\levin\\AppData\\Local\\AmericasLauncher\\sources\\vodka\\target\\release\\vodka.exe";
    s.setup.vodkaFound = true;
    s.setup.gameDir = L"D:\\Games\\Grand Theft Auto VI\\game";
    s.setup.gameFound = true;
    s.setup.modsDir = L"C:\\Users\\levin\\AppData\\Local\\AmericasLauncher\\sources\\vodka\\target\\release\\mods";
    s.setup.modsExists = true;

    const char* sampleCat = R"({
      "schema": 1,
      "components": [
        {
          "id": "luzhook", "name": "LuzHook", "installRoot": "mods", "primaryFile": "LuzHook.dll",
          "required": true, "defaultSelected": true, "restartRequired": true,
          "summaryEn": "Script hook runtime, 6,829 named natives, crash reports & save backups.",
          "summaryDe": "Script-Hook-Laufzeit, 6.829 benannte Natives, Absturzberichte & Spielstand-Backups.",
          "releases": [{ "version": "1.0.0-rc.1", "prerelease": true, "downloadUrl": "https://example/h.zip", "sha256": "aa", "size": 500000 }]
        },
        {
          "id": "luz", "name": "Luz", "installRoot": "mods/Luz", "primaryFile": "Luz.asi",
          "defaultSelected": true, "restartRequired": false,
          "summaryEn": "In-game mod manager, profiles, key conflicts, safe start & live update alerts.",
          "summaryDe": "In-Game Mod-Manager, Profile, Tastenkonflikte, Sicherer Start & Update-Hinweise.",
          "releases": [{ "version": "1.0.0-rc.1", "prerelease": true, "downloadUrl": "https://example/l.zip", "sha256": "bb", "size": 400000, "depends": [{"id":"luzhook","minVersion":"1.0.0-rc.1"}] }]
        },
        {
          "id": "luzmenu", "name": "LuzMenu", "installRoot": "mods/Luz", "primaryFile": "LuzMenu.asi",
          "defaultSelected": true, "restartRequired": false,
          "summaryEn": "Player & vehicle trainer, exact cash, and customisable 6-element driving HUD.",
          "summaryDe": "Spieler- & Fahrzeug-Trainer, exaktes Bargeld und anpassbares 6-Elemente-Fahr-HUD.",
          "releases": [{ "version": "1.0.0-rc.2", "prerelease": true, "downloadUrl": "https://example/m.zip", "sha256": "cc", "size": 600000, "depends": [{"id":"luzhook","minVersion":"1.0.0-rc.1"}] }]
        },
        {
          "id": "luzlink", "name": "LuzLink", "installRoot": "mods/Luz", "primaryFile": "LuzLink.asi",
          "defaultSelected": false, "restartRequired": false,
          "summaryEn": "Two-player story co-op (Jason & Lucia) over an encrypted P2P UDP channel.",
          "summaryDe": "2-Spieler-Koop (Jason & Lucia) über verschlüsselten Peer-to-Peer-UDP-Kanal.",
          "releases": [{ "version": "0.12.0-rc.1", "prerelease": true, "downloadUrl": "https://example/k.zip", "sha256": "dd", "size": 900000, "depends": [{"id":"luzhook","minVersion":"1.0.0-rc.1"}] }]
        }
      ]
    })";
    parseCatalog(sampleCat, s.catalog);
    s.installed.components = {
        {"luzhook", "1.0.0-rc.1", "aa", "2026-12-13T00:00:00Z", {"LuzHook.dll"}, true},
        {"luz", "1.0.0-rc.1", "bb", "2026-12-13T00:00:00Z", {"Luz\\Luz.asi"}, true},
        {"luzmenu", "1.0.0-rc.1", "cc", "2026-12-13T00:00:00Z", {"Luz\\LuzMenu.asi"}, true},
    };
    s.selected = {"luzhook", "luz", "luzmenu"};
    s.plan = buildPlan(s.catalog, s.installed, s.selected, true, false);
    return s;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) {
        fwprintf(stderr, L"installershot <out-prefix>\n");
        return 2;
    }
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool ok = false;
    {
        ComPtr<ID3D11Device> d3d;
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                       nullptr, 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
        if (FAILED(hr))
            hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr,
                                   0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr);
        if (FAILED(hr)) {
            CoUninitialize();
            return 3;
        }

        ComPtr<IDXGIDevice> dxgi;
        d3d.As(&dxgi);
        ComPtr<ID2D1Factory1> d2d;
        D2D1_FACTORY_OPTIONS opts{};
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts,
                          reinterpret_cast<void**>(d2d.GetAddressOf()));
        ComPtr<ID2D1Device> dev;
        ComPtr<ID2D1DeviceContext> dc;
        if (FAILED(d2d->CreateDevice(dxgi.Get(), &dev)) ||
            FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc))) {
            CoUninitialize();
            return 4;
        }
        dc->SetDpi(96, 96);

        ComPtr<IDWriteFactory1> dw;
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory1),
                            reinterpret_cast<IUnknown**>(dw.GetAddressOf()));
        ComPtr<IWICImagingFactory> wic;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));

        D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
            96, 96);
        ComPtr<ID2D1Bitmap1> target;
        dc->CreateBitmap(D2D1::SizeU(W, H), nullptr, 0, &props, &target);

        luz::inst::ui::Renderer renderer;
        if (!renderer.init(d2d.Get(), dw.Get())) {
            CoUninitialize();
            return 5;
        }

        const std::wstring prefix = argv[1];
        auto renderShot = [&](const luz::inst::ui::UiState& st, const wchar_t* suffix) -> bool {
            std::vector<luz::inst::ui::HitTarget> hits;
            dc->SetTarget(target.Get());
            dc->BeginDraw();
            dc->SetTransform(D2D1::Matrix3x2F::Identity());
            renderer.paint(dc.Get(), static_cast<float>(W), static_cast<float>(H), st, hits);
            if (FAILED(dc->EndDraw())) return false;
            return !hits.empty() && savePng(dc.Get(), target.Get(), wic.Get(), prefix + suffix);
        };

        auto sDe = makeSampleState(true);
        auto sEn = makeSampleState(false);
        auto sModal = makeSampleState(true);
        sModal.modal = luz::inst::ui::ModalKind::HookRestartConfirm;

        ok = renderShot(sDe, L"-de.png") && renderShot(sEn, L"-en.png") && renderShot(sModal, L"-modal.png");
        renderer.drop();
    }
    CoUninitialize();
    wprintf(L"%s: installer screenshots written\n", ok ? L"pass" : L"FAIL");
    return ok ? 0 : 1;
}
