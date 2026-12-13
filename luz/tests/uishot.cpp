// Renders Luz's screen with its real drawing code, off screen, into PNGs: no game, no visible window.
//   uishot.exe <background.png> <out-prefix>
// walks through Luz (safe start, the mods, LuzMenu's settings, a key conflict, profiles, Luz's settings, the profile
// toast) and writes a picture of each, <out-prefix>-safe.png and so on, at 2560x1440 over the background, from a mods
// folder of its own in %TEMP% (mods\LuzHook.dll, mods\Luz\...). LANG: de (the default) or en.
#include <windows.h>

#include <d3d11.h>
#include <dcomp.h>
#include <roapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cstdio>
#include <string>

#include "ui/screen.h"

using Microsoft::WRL::ComPtr;

namespace {

constexpr UINT W = 2560, H = 1440;

void touch(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    CloseHandle(h);
}

bool save(ID2D1DeviceContext* dc, ID2D1Bitmap1* target, IWICImagingFactory* wic, const std::wstring& path) {
    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    ComPtr<ID2D1Bitmap1> cpu;
    if (FAILED(dc->CreateBitmap(D2D1::SizeU(W, H), nullptr, 0, &props, &cpu)) ||
        FAILED(cpu->CopyFromBitmap(nullptr, target, nullptr)))
        return false;
    D2D1_MAPPED_RECT map;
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

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) {
        fwprintf(stderr, L"uishot <background.png> <out-prefix> [en|de]\n");
        return 2;
    }
    const std::wstring lang = argc > 3 ? argv[3] : L"de";
    FILE* o_ = nullptr;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    // A layer's mods folder as LuzHook lays it out: LuzHook.dll and the layer DLLs in it, the plugins, manifests and
    // settings in its Luz folder.
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring mods = std::wstring(temp) + L"luz-uishot", dir = mods + L"\\Luz", set = dir + L"\\settings";
    auto empty = [](const std::wstring& d) {
        CreateDirectoryW(d.c_str(), nullptr);
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW((d + L"\\*").c_str(), &fd);
        if (f == INVALID_HANDLE_VALUE) return;
        do DeleteFileW((d + L"\\" + fd.cFileName).c_str());
        while (FindNextFileW(f, &fd));
        FindClose(f);
    };
    empty(mods);
    empty(dir);
    empty(set);
    for (const wchar_t* n : {L"LuzHook.dll", L"worldsmith.dll"}) touch(mods + L"\\" + n);
    for (const wchar_t* n : {L"Luz.asi", L"LuzMenu.asi", L"NightCruise.asi", L"Trainer.asi.off"}) touch(dir + L"\\" + n);
    std::wstring exe(MAX_PATH, L'\0');
    exe.resize(GetModuleFileNameW(nullptr, exe.data(), MAX_PATH));
    const std::wstring manifests = exe.substr(0, exe.find(L"\\build\\")) + L"\\luz\\manifests";
    for (const wchar_t* n : {L"LuzMenu.luz.json", L"LuzHook.luz.json"})
        CopyFileW((manifests + L"\\" + n).c_str(), (dir + L"\\" + n).c_str(), FALSE);
    // worldsmith's manifest, with its settings file here instead of the real one in %LOCALAPPDATA%.
    {
        std::string body;
        FILE* in = nullptr;
        if (_wfopen_s(&in, (manifests + L"\\worldsmith.luz.json").c_str(), L"rb") == 0 && in) {
            char b[4096];
            for (size_t n; (n = fread(b, 1, sizeof(b), in)) > 0;) body.append(b, n);
            fclose(in);
        }
        const std::string from = "%LOCALAPPDATA%\\\\worldsmith\\\\settings.txt";
        size_t at = body.find(from);
        if (at != std::string::npos) body.replace(at, from.size(), "settings\\\\worldsmith-settings.txt");
        FILE* o = nullptr;
        if (_wfopen_s(&o, (dir + L"\\worldsmith.luz.json").c_str(), L"wb") == 0 && o) {
            fwrite(body.data(), 1, body.size(), o);
            fclose(o);
        }
        if (_wfopen_s(&o, (set + L"\\worldsmith-settings.txt").c_str(), L"wb") == 0 && o) {
            fputs("god=0\r\nkey_open=77\r\nkey_act=75\r\nlang=en\r\n", o);
            fclose(o);
        }
    }
    const std::wstring ini = set + L"\\LuzMenu.ini";
    WritePrivateProfileStringW(L"player", L"god", L"1", ini.c_str());
    WritePrivateProfileStringW(L"keys", L"open", L"F8", ini.c_str());  // as worldsmith's
    WritePrivateProfileStringW(L"luz", L"language", lang.c_str(), (set + L"\\Luz.ini").c_str());
    WritePrivateProfileStringW(L"updates", L"check", L"1", (set + L"\\Luz.ini").c_str());
    const std::wstring mockCatalog = set + L"\\mock-catalog.json";
    if (_wfopen_s(&o_, mockCatalog.c_str(), L"wb") == 0 && o_) {
        const char catJson[] =
            "{\"schema\":1,\"components\":["
            "{\"id\":\"luzhook\",\"name\":\"LuzHook\",\"restartRequired\":true,\"releases\":[{\"version\":\"1.0.0-rc.1\",\"prerelease\":true}]},"
            "{\"id\":\"luzmenu\",\"name\":\"LuzMenu\",\"restartRequired\":false,\"releases\":[{\"version\":\"1.0.0-rc.2\",\"prerelease\":true,\"changelogEn\":\"Improved driving HUD and vehicle physics.\",\"changelogDe\":\"Verbessertes Fahr-HUD und Fahrzeug-Physik.\"}]}"
            "]}";
        fwrite(catJson, 1, sizeof(catJson) - 1, o_);
        fclose(o_);
    }
    // The last game ended without closing: NightCruise had been switched on, Invincible too.
    if (_wfopen_s(&o_, (set + L"\\session.txt").c_str(), L"wb") == 0 && o_) {
        fputs("pid=4294967290\r\nrunning=1\r\nchange=NightCruise.asi||0|1\r\nchange=LuzMenu.asi|player.god|0|1\r\n", o_);
        fclose(o_);
    }

    ComPtr<ID3D11Device> d3d;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr,
                                 0, D3D11_SDK_VERSION, &d3d, nullptr, nullptr)))
        return 3;
    ComPtr<IDXGIDevice> dxgi;
    d3d.As(&dxgi);
    ComPtr<ID2D1Factory1> d2d;
    D2D1_FACTORY_OPTIONS opts{};
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts,
                      reinterpret_cast<void**>(d2d.GetAddressOf()));
    ComPtr<ID2D1Device> dev;
    ComPtr<ID2D1DeviceContext> dc;
    if (FAILED(d2d->CreateDevice(dxgi.Get(), &dev)) ||
        FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc)))
        return 4;
    dc->SetDpi(96, 96);
    ComPtr<IDWriteFactory1> dw;
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory1),
                        reinterpret_cast<IUnknown**>(dw.GetAddressOf()));
    ComPtr<IWICImagingFactory> wic;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));

    ComPtr<IWICBitmapDecoder> dec;
    ComPtr<IWICBitmapFrameDecode> fr;
    ComPtr<IWICFormatConverter> conv;
    ComPtr<ID2D1Bitmap1> bg;
    if (FAILED(wic->CreateDecoderFromFilename(argv[1], nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) ||
        FAILED(dec->GetFrame(0, &fr)) || FAILED(wic->CreateFormatConverter(&conv)) ||
        FAILED(conv->Initialize(fr.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                WICBitmapPaletteTypeMedianCut)) ||
        FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &bg)))
        return 5;

    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96,
        96);
    ComPtr<ID2D1Bitmap1> target;
    dc->CreateBitmap(D2D1::SizeU(W, H), nullptr, 0, &props, &target);

    luz::ui::Screen screen(dir, L"LuzHook.dll", L"Luz.asi", L"LuzHook", L"1.0.0-rc.1");
    screen.setCatalogUrlOverride(L"file://" + mockCatalog);
    luz::ui::Gfx g{d2d.Get(), dc.Get(), dw.Get()};
    double t = 10;
    bool frameFailed = false;
    auto frame = [&] {
        dc->SetTarget(target.Get());
        dc->BeginDraw();
        dc->SetTransform(D2D1::Matrix3x2F::Identity());
        dc->DrawBitmap(bg.Get(), D2D1::RectF(0, 0, static_cast<float>(W), static_cast<float>(H)));
        screen.tick(t);
        screen.paint(g, static_cast<float>(W), static_cast<float>(H), t);
        HRESULT hr = dc->EndDraw();
        if (FAILED(hr)) { frameFailed = true; fwprintf(stderr, L"EndDraw: 0x%08lx\n", hr); }
        t += 1 / 60.0;
    };
    auto run = [&](double seconds) {
        for (double end = t + seconds; t < end;) frame();
    };
    const std::wstring out = argv[2];
    int failed = 0;
    auto shot = [&](const wchar_t* name) { failed += !save(dc.Get(), target.Get(), wic.Get(), out + name); };
    auto press = [&](luz::ui::Key k, int n = 1) {
        for (int i = 0; i < n; i++) screen.key(k);
    };
    auto check = [&](bool ok, const wchar_t* what) {
        wprintf(L"%s: %s\n", ok ? L"pass" : L"FAIL", what);
        failed += !ok;
    };
    using luz::ui::Key;
    auto iniVal = [&](const wchar_t* sec, const wchar_t* key) {
        wchar_t v[32];
        GetPrivateProfileStringW(sec, key, L"", v, 32, ini.c_str());
        return std::wstring(v);
    };
    auto luzVal = [&](const wchar_t* sec, const wchar_t* key) {
        wchar_t value[64]{};
        GetPrivateProfileStringW(sec, key, L"", value, 64, (set + L"\\Luz.ini").c_str());
        return std::wstring(value);
    };
    auto exists = [&](const wchar_t* n) { return GetFileAttributesW((dir + L"\\" + n).c_str()) != INVALID_FILE_ATTRIBUTES; };

    // Safe start: Luz opens by itself and offers to undo the last game's changes.
    check(screen.open(), L"safe start: Luz opens by itself after a game that did not close");
    run(0.12);
    shot(L"-open.png");
    run(1.4);
    shot(L"-safe.png");
    press(Key::Switch);  // Undo these changes
    run(0.6);
    check(exists(L"NightCruise.asi.off") && iniVal(L"player", L"god") == L"0",
          L"safe start: undone (NightCruise off again, Invincible back to 0)");
    run(1.0);
    shot(L"-lit.png");

    // The list: LuzHook (settings, always on), LuzMenu, NightCruise, Trainer, worldsmith.
    press(Key::Switch);  // LuzHook: refused
    run(0.3);
    check(GetFileAttributesW((mods + L"\\LuzHook.dll").c_str()) != INVALID_FILE_ATTRIBUTES, L"LuzHook can't be switched off");
    press(Key::Down, 2);  // NightCruise
    press(Key::Switch);
    run(0.6);
    shot(L"-switched.png");
    press(Key::Left);
    run(0.21);
    shot(L"-favorite.png");
    check(luzVal(L"favorites",L"NightCruise.asi")==L"1",L"favorite persists under the original filename");
    press(Key::Left);
    run(0.3);
    check(luzVal(L"favorites",L"NightCruise.asi")==L"0",L"favorite follows selection after sorting");
    check(exists(L"NightCruise.asi"), L"switched NightCruise on by renaming it");
    press(Key::Up);  // LuzMenu
    press(Key::Right);
    run(0.6);
    shot(L"-settings.png");
    press(Key::Down, 4);  // Player: Running speed
    press(Key::Right, 2);
    run(0.6);
    shot(L"-slider.png");
    check(iniVal(L"player", L"runRate") == L"1.1", L"Running speed written to settings\\LuzMenu.ini as 1.1");
    press(Key::Down, 11);  // Keys: Open LuzMenu, F8 like worldsmith's
    run(0.6);
    shot(L"-conflict.png");
    press(Key::Switch);
    run(0.3);
    shot(L"-capture.png");
    screen.key(Key::Capture, VK_ESCAPE);
    run(0.1);
    press(Key::TabNext);  // Profiles
    run(0.4);
    press(Key::Switch);  // save the mods that are on now
    run(0.8);
    shot(L"-profiles.png");
    press(Key::Delete);
    run(0.3);
    shot(L"-confirm.png");
    check(GetFileAttributesW((set + L"\\profiles.txt").c_str()) != INVALID_FILE_ATTRIBUTES, L"a profile saved");
    press(Key::TabNext);  // Luz
    run(0.8);
    shot(L"-luz.png");
    using namespace luz::ui;
    check(skyAt(4)==Sky::Night && skyAt(5)==Sky::Dawn && skyAt(8)==Sky::Day && skyAt(17)==Sky::Sunset &&
          skyAt(20)==Sky::Dusk && skyAt(23)==Sky::Night && skyAt(-1)==Sky::Sunset,L"clock boundaries and fallback");
    press(Key::Down,3);
    run(0.5);
    for (auto scene : {std::pair{6,L"-dawn.png"}, {12,L"-day.png"}, {18,L"-sunset.png"}, {21,L"-dusk.png"}, {0,L"-night.png"}}) {
        feed().hour=scene.first;
        run(0.15);
        shot(scene.second);
    }
    press(Key::Right);
    run(0.3);
    check(luzVal(L"ui",L"design")==L"dawn",L"manual design saved");
    press(Key::Left);
    press(Key::Down);
    press(Key::Right);
    run(0.4);
    check(luzVal(L"ui",L"transparency")==L"25",L"transparency saved");
    press(Key::Down);
    press(Key::Right);
    run(0.5);
    check(g.glass.strength>0.49f && g.glass.strength<0.51f,L"blur strength passed to compositor");
    shot(L"-appearance.png");
    press(Key::TabNext);
    run(0.5);
    shot(L"-history.png");
    press(Key::TabNext);
    run(0.6);
    shot(L"-updates.png");
    press(Key::Back);  // close
    run(0.5);
    press(Key::TabPrev);  // ignored while closed
    screen.key(Key::NextProfile);
    run(0.9);
    shot(L"-toast.png");
    auto& journal=feed();
    journal.post(L"LUZMENU",L"Gesundheit wiederhergestellt  ·  132 → 200",Tone::Success,Icon::Health);
    journal.post(L"LUZMENU",L"Gesundheit wiederhergestellt  ·  132 → 200",Tone::Success,Icon::Health);
    run(0.6);
    check(Notices::history().front().count==2,L"duplicate notifications merge");
    journal.post(L"LUZ",L"F8 ist doppelt belegt",Tone::Warning,Icon::Conflict);
    run(0.6);
    shot(L"-stack.png");
    run(3.0);
    check(!screen.active(),L"stack expires");
    check(!frameFailed, L"all frames completed");
    screen.onStop();
    screen.onDeviceLost();
    // Fresh hook session without a crash or a conflicting key.
    journal.greeted=0;
    journal.hour=18;
    WritePrivateProfileStringW(L"keys",L"open",L"F2",ini.c_str());
    WritePrivateProfileStringW(L"updates", L"check", L"0", (set + L"\\Luz.ini").c_str());
    Screen fresh(dir,L"LuzHook.dll",L"Luz.asi",L"LuzHook",L"1.0.0-rc.1");
    auto bannerFrame=[&](double when) {
        dc->SetTarget(target.Get());
        dc->BeginDraw();
        dc->DrawBitmap(bg.Get(),D2D1::RectF(0,0,float(W),float(H)));
        fresh.tick(when);
        fresh.paint(g,float(W),float(H),when);
        check(SUCCEEDED(dc->EndDraw()),L"banner renders");
    };
    bannerFrame(0);
    bannerFrame(1);
    check(fresh.active(),L"banner shown once");
    shot(L"-welcome.png");
    fresh.tick(6);
    check(!fresh.active(),L"banner expires");
    fresh.onStop();
    Screen reloaded(dir,L"LuzHook.dll",L"Luz.asi",L"LuzHook",L"1.0.0-rc.1");
    reloaded.tick(0);
    check(!reloaded.active(),L"no repeat on plugin reload");
    reloaded.onStop();

    Kit sample;
    dc->BeginDraw();
    sample.prepare(g, H);
    check(sample.logo(g, argv[1], 100, 100, true), L"decode and draw a local logo");
    check(!sample.logo(g, dir + L"\\missing.png", 100, 100, true), L"missing logo falls back to monogram");
    dc->Clear(D2D1::ColorF(0x171427));
    for (int i = 0; i < 11; ++i)
        sample.icon(g, static_cast<Icon>(i), W - 1050.f + i * 100, 55, 55,
                    D2D1::ColorF(i % 2 ? 0x60efda : 0xff97af));
    check(SUCCEEDED(dc->EndDraw()), L"render all category icons");
    shot(L"-icons.png");

    // Exercise both composition targets on an invisible window, including safe fallback on older hosts.
    if (SUCCEEDED(RoInitialize(RO_INIT_MULTITHREADED))) {
        HWND hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW |
                                    WS_EX_TOPMOST | WS_EX_NOREDIRECTIONBITMAP, L"STATIC", L"Luz test",
                                    WS_POPUP, 0, 0, 800, 600, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        ComPtr<IDCompositionDevice> compositor;
        ComPtr<IDCompositionTarget> front;
        bool ready = hwnd && SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA) &&
                     SUCCEEDED(DCompositionCreateDevice(dxgi.Get(), IID_PPV_ARGS(&compositor))) &&
                     SUCCEEDED(compositor->CreateTargetForHwnd(hwnd, TRUE, &front));
        if (ready && updateGlass(hwnd, {20, 20, 400, 480, 18, 0.45f})) {
            check(updateGlass(hwnd, {30, 20, 410, 480, 18, 0.8f}) && updateGlass(hwnd, {}),
                  L"composition backdrop initialized, changed and hidden");
        } else {
            wprintf(L"backdrop unavailable, using transparent fallback\n");
        }
        closeGlass();
        front.Reset();
        compositor.Reset();
        if (hwnd) DestroyWindow(hwnd);
        RoUninitialize();
    }
    wprintf(L"%s: pictures written\n", failed ? L"FAIL" : L"pass");
    return failed ? 1 : 0;
}
