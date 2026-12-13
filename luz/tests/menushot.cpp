// Renders LuzMenu's card with its real drawing code, off screen, into PNGs, over a game that isn't there: the
// snapshot is made up here. Also checks what the keys do (LuzMenu.ini written, what the script thread is asked).
//   menushot.exe <background.png> <out-prefix> [de|en]
#include <windows.h>

#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cstdio>
#include <string>

#include "core/manifest.h"
#include "menu/menu.h"
#include "menu/catalog.h"

using Microsoft::WRL::ComPtr;
using luz::menu::Key;

namespace {

constexpr UINT W = 2560, H = 1440;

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
    bool ok = SUCCEEDED(wic->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
              SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
              SUCCEEDED(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache)) &&
              SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
              SUCCEEDED(frame->SetSize(W, H));
    WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
    ok = ok && SUCCEEDED(frame->SetPixelFormat(&fmt)) && SUCCEEDED(frame->WritePixels(H, map.pitch, map.pitch * H, map.bits)) &&
         SUCCEEDED(frame->Commit()) && SUCCEEDED(enc->Commit());
    cpu->Unmap();
    return ok;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) {
        fwprintf(stderr, L"menushot <background.png> <out-prefix> [de|en]\n");
        return 2;
    }
    const std::string lang = argc > 3 && std::wstring(argv[3]) == L"en" ? "en" : "de";
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring dir = std::wstring(temp) + L"luz-menushot";
    CreateDirectoryW(dir.c_str(), nullptr);
    CreateDirectoryW((dir + L"\\settings").c_str(), nullptr);
    const std::wstring ini = dir + L"\\settings\\LuzMenu.ini";
    DeleteFileW(ini.c_str());
    luz::iniSet(ini, "luzmenu.language", lang);
    luz::iniSet(ini, "player.runRate", "2");  // restored at start
    luz::iniSet(ini, "pin.stamina", "100");

    ComPtr<ID3D11Device> d3d;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                                 D3D11_SDK_VERSION, &d3d, nullptr, nullptr)))
        return 3;
    ComPtr<IDXGIDevice> dxgi;
    d3d.As(&dxgi);
    ComPtr<ID2D1Factory1> d2d;
    D2D1_FACTORY_OPTIONS opts{};
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts,
                      reinterpret_cast<void**>(d2d.GetAddressOf()));
    ComPtr<ID2D1Device> dev;
    ComPtr<ID2D1DeviceContext> dc;
    if (FAILED(d2d->CreateDevice(dxgi.Get(), &dev)) || FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc)))
        return 4;
    dc->SetDpi(96, 96);
    ComPtr<IDWriteFactory1> dw;
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory1), reinterpret_cast<IUnknown**>(dw.GetAddressOf()));
    ComPtr<IWICImagingFactory> wic;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> fr;
    ComPtr<IWICFormatConverter> conv;
    ComPtr<ID2D1Bitmap1> bg;
    if (FAILED(wic->CreateDecoderFromFilename(argv[1], nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &fr)) || FAILED(wic->CreateFormatConverter(&conv)) ||
        FAILED(conv->Initialize(fr.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                WICBitmapPaletteTypeMedianCut)) ||
        FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &bg)))
        return 5;
    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    ComPtr<ID2D1Bitmap1> target;
    dc->CreateBitmap(D2D1::SizeU(W, H), nullptr, 0, &props, &target);

    // The game, made up: Lucia, hurt, two stars, some cash.
    luz::menu::Shared shared;
    luz::menu::Snapshot snap;
    snap.hasNatives = snap.hasCashCheat = snap.inWorld = true;
    snap.character = 2;
    snap.health = 132;
    snap.healthMax = 200;
    snap.wanted = 2;
    snap.stamina = 60;
    snap.staminaMax = 100;
    const float vitals[6] = {80, 40, 100, 10, 55, 70};
    for (int i = 0; i < 6; i++) snap.vital[i] = vitals[i], snap.vitalMax[i] = 100;
    snap.cashKnown = true;
    snap.cash = 48210;
    shared.setSnapshot(snap);

    namespace m = luz::menu;
    int failed = 0;
    auto check = [&](bool ok, const wchar_t* what) {
        wprintf(L"%s: %s\n", ok ? L"pass" : L"FAIL", what);
        failed += !ok;
    };
    luz::menu::MenuScreen screen(dir, L"LuzHook", L"1.0.0", &shared);
    check(shared.want[m::kRunRate] == 200 && shared.pinned[m::kStamina] == 1000 && shared.want[m::kGod] == 0,
          L"start: running speed and the stamina pin restored from LuzMenu.ini");
    luz::ui::Gfx g{d2d.Get(), dc.Get(), dw.Get()};
    double t = 10;
    auto frame = [&] {
        dc->SetTarget(target.Get());
        dc->BeginDraw();
        dc->SetTransform(D2D1::Matrix3x2F::Identity());
        dc->DrawBitmap(bg.Get(), D2D1::RectF(0, 0, static_cast<float>(W), static_cast<float>(H)));
        screen.tick(t);
        screen.paint(g, static_cast<float>(W), static_cast<float>(H), t);
        HRESULT hr = dc->EndDraw();
        if (FAILED(hr)) { ++failed; fwprintf(stderr, L"EndDraw: 0x%08lx\n", hr); }
        t += 1 / 60.0;
    };
    auto run = [&](double seconds) {
        for (double end = t + seconds; t < end;) frame();
    };
    const std::wstring out = argv[2];
    auto shot = [&](const wchar_t* name) { failed += !save(dc.Get(), target.Get(), wic.Get(), out + name); };
    auto press = [&](Key k, int n = 1) {
        for (int i = 0; i < n; i++) screen.key(k);
    };
    auto iniVal = [&](const char* key) { return luz::iniGet(ini, key, ""); };
    auto type = [&](const wchar_t* text) {
        for (const wchar_t* c = text; *c; c++) screen.key(Key::Char, *c);
    };
    // The last SetLive for live value L the card asked the game for (-1: none), and every other action dropped.
    auto takeLive = [&](int l) {
        int v = -1;
        for (const m::Action& a : shared.takeActions())
            if (a.act == m::Act::SetLive && a.arg == l) v = a.value;
        return v;
    };

    press(Key::Open);
    run(0.12);
    shot(L"-open.png");
    run(1.2);
    shot(L"-player.png");

    // Health: live, set, pinned.
    press(Key::Right);
    run(0.2);
    check(takeLive(m::kHealth) == 134, L"health: 6 sets it one step (1 % of 200) higher, once");
    press(Key::Select);
    run(0.4);
    check(shared.pinned[m::kHealth] == 134 && iniVal("pin.health") == "134", L"health: 5 pins it where it was set");
    shot(L"-health.png");

    // Maximum health and healing by itself: sliders.
    press(Key::Down);
    press(Key::Right, 2);
    press(Key::Down);
    screen.key(Key::Select);
    run(0.3);
    check(shared.want[m::kMaxHealth] == 110 && shared.want[m::kRegen] == 50 && iniVal("player.regen") == "5",
          L"maximum health 110 %, healing by itself x5");
    shot(L"-condition.png");
    screen.key(Key::Default);
    press(Key::Up);
    screen.key(Key::Default);
    run(0.2);

    // Stamina: pinned from the INI; 5 unpins it, 5 pins it full again; 4 and 6 do nothing.
    press(Key::Down, 2);
    press(Key::Select);
    run(0.2);
    check(shared.pinned[m::kStamina] == m::kUnpinned && iniVal("pin.stamina").empty(), L"stamina: 5 unpins it");
    press(Key::Select);
    press(Key::Right);
    run(0.3);
    check(shared.pinned[m::kStamina] == 1000 && takeLive(m::kStamina) == -1, L"stamina: pinned full, not settable");

    // The vitals' page.
    press(Key::Down, 2);
    press(Key::Select);
    run(0.1);
    press(Key::Right);
    press(Key::Down);
    press(Key::Select);
    run(0.6);
    check(takeLive(m::kVital0) == 810 && shared.pinned[m::kVital0 + 1] == 400 && iniVal("pin.vital2") == "40",
          L"vitals: a page of six, set and pinned in percent");
    shot(L"-vitals.png");
    press(Key::Back);
    run(0.4);

    // Invincible, then the running speed typed, back to the game's and to it again.
    press(Key::Down, 3);
    press(Key::Select);
    run(.5);
    shot(L"-body.png");
    shared.takeActions();
    press(Key::Select);
    run(.1);
    auto extras=shared.takeActions();
    check(extras.size()==1 && extras[0].act==m::Act::Control && extras[0].arg==m::Refill,L"body care");
    press(Key::Back);
    press(Key::Down);
    press(Key::Select);
    run(0.2);
    check(shared.want[m::kGod] == 1 && iniVal("player.god") == "1", L"invincible: on, written");
    press(Key::Down, 2);
    press(Key::Right, 4);  // Gliding 20 %
    press(Key::Down);
    run(0.3);
    check(shared.want[m::kGlide] == 20, L"gliding: 20 %");
    type(L"1,85");
    run(0.3);
    shot(L"-typing.png");
    press(Key::Select);
    run(0.2);
    check(shared.want[m::kRunRate] == 185 && iniVal("player.runRate") == "1.85", L"running speed: 1,85 typed, x1.85 written");
    screen.key(Key::Default);
    run(0.2);
    check(shared.want[m::kRunRate] == 100 && iniVal("player.runRate") == "1", L"running speed: Del gives the game's back");
    press(Key::Select);
    run(0.4);
    check(shared.want[m::kRunRate] == 185, L"running speed: 5 switches back to yours");
    shot(L"-run.png");
    type(L"x");
    press(Key::Select);
    run(0.2);
    check(shared.want[m::kRunRate] == 185, L"running speed: what is no number changes nothing");

    // Swimming speed, then jump height: held, the steps stay small at first.
    press(Key::Down);
    type(L"2.5");
    press(Key::Select);
    run(0.2);
    check(shared.want[m::kSwim] == 25 && iniVal("player.swimSpeed") == "2.5", L"swimming speed: x2.5 typed");
    press(Key::Down);
    press(Key::Right, 5);
    run(0.4);
    check(shared.want[m::kJump] == 15 && iniVal("player.jumpHeight") == "1.5", L"jump height: five presses, x1.5");
    shot(L"-jump.png");
    screen.hold(Key::Right);  // held for a second: repeats, in growing steps
    run(1.0);
    screen.hold(Key::Open);
    run(0.2);
    const int heldTo = shared.want[m::kJump];
    check(heldTo >= 30, L"jump height: 6 held for a second climbs on by itself, faster and faster");
    screen.key(Key::Default);
    press(Key::Right, 5);
    run(0.3);

    // The wanted level: a star more, then pinned there.
    press(Key::Down);
    press(Key::Right);
    run(0.1);
    check(takeLive(m::kWanted) == 3, L"wanted level: 6 asks the game for one star more");
    press(Key::Select);
    run(0.5);
    check(shared.pinned[m::kWanted] == 3, L"wanted level: pinned at three");
    shot(L"-wanted.png");
    press(Key::Down);
    press(Key::Left, 2);
    press(Key::Down);
    type(L"50");
    press(Key::Select);
    press(Key::Down);
    press(Key::Right);
    press(Key::Down);
    press(Key::Left, 3);
    run(0.4);
    check(shared.want[m::kMaxWanted] == 3 && shared.want[m::kWantedRate] == 50 && shared.want[m::kIgnore] == 1 && iniVal("player.visibility") == "85",
          L"highest wanted level 3, the police ignore you, 85 % visible");
    shot(L"-noticed.png");
    press(Key::Down, 2);  // +$250,000
    run(0.4);
    shot(L"-cash.png");
    press(Key::Down);  // Reset this tab
    press(Key::Select);
    run(0.5);
    bool allGame = true;
    for (int f = 0; f < m::kFeatureCount; f++) allGame &= shared.want[f] == m::kFeatureRange[f].game;
    for (int l = 0; l < m::kLiveCount; l++) allGame &= shared.pinned[l] == m::kUnpinned;
    check(allGame && iniVal("player.god") == "0" && iniVal("pin.wanted").empty(), L"reset: every value the game's, no pin");
    shot(L"-reset.png");
    press(Key::TabNext);  // Vehicle: on foot first
    run(0.6);
    shot(L"-vehicle-foot.png");
    snap.vehicle = true;
    snap.vehicleId = 7;
    snap.vehicleModel = m::vehicleOf(kVehicles.groups[0].models[0].key);
    snap.body = 640;
    snap.engine = 910;
    snap.speed = 24.f;
    snap.hasCashSet = snap.hasSpawn = true;
    shared.setSnapshot(snap);
    run(0.4);
    shot(L"-vehicle.png");
    press(Key::Down,6);
    press(Key::Select);
    run(.5);
    shot(L"-service.png");
    shared.takeActions();
    press(Key::Select);
    run(.1);
    extras=shared.takeActions();
    check(extras.size()==1 && extras[0].act==m::Act::Control && extras[0].arg==m::WashCar,L"vehicle service");
    press(Key::Back);
    press(Key::Down);  // Engine power (headers are skipped)
    press(Key::Right);
    press(Key::Right);
    run(0.4);
    check(shared.want[m::kVehPower] > 10 && !iniVal("vehicle.power").empty(), L"vehicle tab: engine power to vehicle.power");
    shot(L"-vehicle-power.png");
    for (int i = 0; i < 7; i++) press(Key::Up);  // Spawn a vehicle
    press(Key::Select);
    run(0.5);
    press(Key::Down);  // Category
    run(0.4);
    shot(L"-vehicle-spawn.png");
    std::vector<int> seen(m::vehicleCount());
    bool sorted = true;
    for (const auto& group : m::vehicleCatalog()) {
        std::wstring previous;
        for (int id : group.models) {
            ++seen.at(id);
            const auto name = m::vehicleName(id);
            sorted = sorted && !name.empty() && previous <= name;
            previous = name;
        }
    }
    for (int count : seen) sorted = sorted && count == 1;
    check(sorted, L"vehicle browser: every original model exactly once, alphabetical");
    press(Key::Select);
    run(0.4);
    shot(L"-categories.png");
    press(Key::Down);
    press(Key::Back);
    press(Key::Up);
    press(Key::Select);  // entry off
    press(Key::Down, 2);
    run(0.4);
    shot(L"-models.png");
    press(Key::Down, 5);
    run(0.4);
    shot(L"-photo.png");
    press(Key::Up, 5);
    shared.takeActions();
    press(Key::Select);
    run(0.2);
    auto spawned = shared.takeActions();
    check(spawned.size() == 1 && spawned[0].act == m::Act::Spawn && !spawned[0].arg &&
          spawned[0].value == m::vehicleCatalog()[0].models[0], L"first row spawns immediately without entry");
    press(Key::Down, 7);
    press(Key::Select);
    run(0.4);
    check(shared.takeActions().empty(), L"more only expands the list");
    press(Key::Select);
    run(0.2);
    spawned = shared.takeActions();
    check(spawned.size() == 1 && spawned[0].value == m::vehicleCatalog()[0].models[7], L"first additional model");
    press(Key::Up, 9);
    press(Key::Select);
    press(Key::Down);
    press(Key::Right);
    press(Key::Down);
    press(Key::Select);
    run(0.3);
    spawned = shared.takeActions();
    check(spawned.size() == 1 && spawned[0].arg && spawned[0].value == m::vehicleCatalog()[1].models[0],
          L"category change and direct entry");
    press(Key::Back);
    run(0.3);
    press(Key::Up);  // Wrap from spawn to reset
    press(Key::Select);
    run(0.3);
    check(shared.want[m::kVehPower] == 10 && iniVal("player.god") == "0", L"vehicle tab: reset only the vehicle's");
    snap.inventoryAvailable = snap.inventoryReady = true;
    snap.owned.set(0);
    snap.owned.set(3);
    shared.setSnapshot(snap);
    press(Key::TabNext);
    run(0.5);
    check(shared.inventoryVisible, L"inventory requests a scan only while visible");
    press(Key::Down);
    press(Key::Select);
    run(0.6);
    check(iniVal(("inventory0.item" + std::to_string(m::catalogEntries()[0].key)).c_str()) == "1", L"inventory stores favorite");
    shot(L"-inventory.png");
    press(Key::Up);
    press(Key::Select);
    run(0.4);
    shot(L"-views.png");
    press(Key::Up);
    press(Key::Back);
    press(Key::Select);
    press(Key::Down);
    press(Key::Select);
    run(0.4);
    shot(L"-catalog.png");
    snap.posKnown = true;
    snap.x = 45; snap.y = -125; snap.z = 8;
    snap.waypoint = {1480,220,4};
    shared.setSnapshot(snap);
    shared.takeActions();
    press(Key::TabNext);
    run(.5);
    shot(L"-travel.png");
    press(Key::Select);
    press(Key::Down,2);
    press(Key::Select);
    run(.3);
    auto trips = shared.takeActions();
    check(trips.size()==1 && trips[0].act==m::Act::Waypoint && !iniVal("travel.spot1").empty(),L"map request and save location");
    snap.x = 843;
    shared.setSnapshot(snap);
    run(.3);
    press(Key::Select);
    press(Key::Default);
    run(.3);
    trips = shared.takeActions();
    check(trips.size()==1 && trips[0].act==m::Act::Travel && trips[0].destination.x==45 &&
          trips[0].arg==1 && iniVal("travel.spot1").empty(),L"saved trip and clear");
    press(Key::Down,5);
    press(Key::Select);
    run(.5);
    shot(L"-places.png");
    press(Key::Select);
    run(.3);
    trips = shared.takeActions();
    check(trips.size()==1 && trips[0].act==m::Act::Travel && trips[0].destination.valid() && !trips[0].arg,L"mission location");
    press(Key::Back);
    press(Key::TabNext);
    snap.session.minutes=1110;
    shared.setSnapshot(snap);
    run(.5);
    shot(L"-world.png");
    press(Key::Select);
    run(.5);
    shot(L"-presets.png");
    press(Key::Down,2);
    press(Key::Select);
    run(.1);
    extras=shared.takeActions();
    check(extras.size()==1 && extras[0].arg==m::ScenePick && extras[0].value==6,L"midnight drive");
    press(Key::Back);
    press(Key::Down);
    press(Key::Select);
    run(.5);
    shot(L"-weather.png");
    press(Key::Left);
    press(Key::Select);
    run(.1);
    extras=shared.takeActions();
    check(extras.size()==1 && extras[0].arg==m::WeatherPick && extras[0].value==11,L"automatic weather");
    press(Key::Back);
    press(Key::Down,5);
    press(Key::Left);
    run(.1);
    extras=shared.takeActions();
    check(extras.size()==1 && extras[0].arg==m::Minute && extras[0].value==-1 &&
          m::shiftClock(0,-1)==1439 && m::shiftClock(1439,1)==0,L"clock across midnight");
    check(m::nextDayPart(0,-1)==1080 && m::nextDayPart(1080,1)==0 && m::nextDayPart(750,-1)==720,L"day part shortcuts");
    press(Key::Down,3);
    press(Key::Left);
    press(Key::Down,3);
    press(Key::Select);
    run(.4);
    extras=shared.takeActions();
    check(extras.size()==2 && extras[0].arg==m::Traffic && extras[0].value==-1 && extras[1].arg==m::ResetWorld,L"traffic and reset");
    shot(L"-density.png");
    press(Key::TabNext);  // HUD
    run(0.6);
    shot(L"-hud-tab.png");
    press(Key::Select);
    run(0.3);
    check(iniVal("hud.speed") == "1", L"HUD tab: 5 switches the speedometer on");
    press(Key::Select);
    run(0.2);
    press(Key::TabNext);  // Settings
    run(0.6);
    shot(L"-settings.png");

    // Luz (or a hand) writes LuzMenu.ini while LuzMenu runs: read again.
    Sleep(20);
    luz::iniSet(ini, "player.visibility", "0");
    luz::iniSet(ini, "pin.wanted", "0");
    run(0.7);
    check(shared.want[m::kVisibility] == 0 && shared.pinned[m::kWanted] == 0, L"LuzMenu.ini changed on disk: read again");

    // An action's result while the card is closed: the toast.
    press(Key::Open);
    run(0.5);
    shared.addResult({"Healed",true,132,200});
    run(0.6);
    shot(L"-toast.png");
    shared.addResult({"The cash cheat did not run (LuzHook.log says why)", false});
    run(0.5);
    shot(L"-toast-error.png");
    run(3.0);
    check(!screen.active(), L"toast: stacked success and error expire");

    // The HUD, every display on, while the card is closed: a chase in a car.
    Sleep(20);
    for (const char* k : {"hud.speed", "hud.coords", "hud.fps", "hud.wanted", "hud.pins", "hud.vitals"}) luz::iniSet(ini, k, "1");
    run(0.7);
    snap.posKnown = true;
    snap.x = -312.46f, snap.y = 1245.9f, snap.z = 18.2f, snap.heading = 37;
    snap.speed = 41.4f;
    snap.tripMetres = 3742;
    snap.wanted = 3;
    shared.pinned[m::kWanted] = m::kUnpinned;
    shared.pinned[m::kStamina] = 1000;
    shared.pinned[m::kHealth] = 132;
    snap.inVehicle = true;
    snap.fps = 61.7f;
    snap.stamina = 100;
    shared.setSnapshot(snap);
    t += 82.0;  // advance the test clock without drawing thousands of identical frames
    run(1.0);
    check(screen.active(), L"HUD: shown while the card is closed");
    for (float fps : {57.f,56.f,60.f,58.f,55.f,51.f,55.f,58.f,60.f,61.f,60.f,58.f,55.f,51.f,57.f,61.f,60.f,58.f,64.f,60.f,62.f,63.f,59.f}) {
        snap.fps = fps;
        shared.setSnapshot(snap);
        t += 0.51;
        run(0.01);
    }
    shot(L"-hud.png");
    shared.addResult({"Healed",true,132,200});
    run(0.6);
    shot(L"-hud-notice.png");
    for (int i=0; i<3; ++i) {
        const auto label = L"Test " + std::to_wstring(i+1);
        luz::ui::feed().post(L"LUZ", label.c_str(), luz::ui::Tone::Info, luz::ui::Icon::Settings);
    }
    run(0.5);
    check(luz::ui::feed().reservedHeight > 450, L"HUD: four notices reserve the upper right");
    shot(L"-hud-stack.png");
    run(3.0);
    snap.wanted = 0;
    snap.inVehicle = false;
    snap.speed = 5.1f;
    snap.tripMetres = 62;
    snap.heading = 271;
    snap.fps = 41;
    shared.setSnapshot(snap);
    Sleep(20);
    luz::iniSet(ini, "hud.place", "bottom");
    luz::iniSet(ini, "hud.unit", "mph");
    luz::iniSet(ini, "hud.size", "large");
    luz::iniSet(ini, "hud.dial", "compact");
    run(1.0);
    shot(L"-hud-escaped.png");
    Sleep(20);
    for (const char* k : {"hud.speed", "hud.coords", "hud.fps", "hud.wanted", "hud.pins", "hud.vitals"}) luz::iniSet(ini, k, "0");
    run(1.0);
    check(!screen.active(), L"HUD: all off, nothing drawn");
    Sleep(20);
    luz::iniSet(ini, "hud.speed", "1");
    luz::iniSet(ini, "hud.vehiclesOnly", "1");
    run(0.7);
    shot(L"-hud-hidden.png");
    snap.inVehicle = true;
    shared.setSnapshot(snap);
    run(0.5);
    shot(L"-hud-vehicle.png");
    snap.inWorld = false;
    shared.setSnapshot(snap);
    press(Key::Open);
    press(Key::TabPrev,5);
    run(0.6);
    shot(L"-waiting.png");
    wprintf(L"%s: pictures written\n", failed ? L"FAIL" : L"pass");
    return failed ? 1 : 0;
}
