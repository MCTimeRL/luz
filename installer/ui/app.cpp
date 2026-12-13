#include "app.h"

#include <dwmapi.h>
#include <shobjidl.h>
#include <windowsx.h>

#include <algorithm>
#include <thread>

#include "core/self_install.h"

namespace luz::inst::ui {
namespace {

constexpr UINT WM_APP_CATALOG_DONE = WM_APP + 1;
constexpr UINT WM_APP_PROGRESS = WM_APP + 2;
constexpr UINT WM_APP_WORK_DONE = WM_APP + 3;
constexpr UINT_PTR kTimerAutoClose = 1;
constexpr UINT_PTR kTimerLivePoll = 2;

const wchar_t* kWndClass = L"LuzInstallerWindowV1";

bool ptInRect(const D2D1_RECT_F& r, float x, float y) {
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

}  // namespace

App::App(LaunchOptions opts) : opts_(std::move(opts)) {
    state_.fromGame = opts_.fromGame;
    state_.autoUpdateMode = opts_.autoUpdate;

    InstallerConfig cfg;
    const bool hasCfg = loadInstallerConfig(cfg);
    if (cfg.language == "de") state_.german = true;
    else if (cfg.language == "en") state_.german = false;
    else state_.german = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN;
    state_.includePrerelease = cfg.includePrerelease;
    state_.desktopShortcut = cfg.desktopShortcut;

    state_.setup = detectVodkaSetup(hasCfg ? &cfg : nullptr, opts_.modsOverride);
    if (!opts_.noSelfInstall) {
        ensureSelfInstalled(state_.desktopShortcut, nullptr);
        saveRegistrySetupPaths(state_.setup.modsDir, state_.setup.gameDir, state_.setup.vodkaExe);
    }
    refreshLiveAndInstalled();
}

App::~App() {
    cancel_.store(true);
    renderer_.drop();
}

void App::persistConfig() {
    InstallerConfig cfg;
    cfg.vodkaExe = state_.setup.vodkaExe;
    cfg.gameDir = state_.setup.gameDir;
    cfg.modsDir = state_.setup.modsDir;
    cfg.language = state_.german ? "de" : "en";
    cfg.includePrerelease = state_.includePrerelease;
    cfg.desktopShortcut = state_.desktopShortcut;
    saveInstallerConfig(cfg);
    if (!opts_.noSelfInstall) {
        saveRegistrySetupPaths(state_.setup.modsDir, state_.setup.gameDir, state_.setup.vodkaExe);
    }
}

void App::refreshLiveAndInstalled() {
    state_.liveGame = findLiveGame(state_.setup.modsDir, opts_.gamePid);
    state_.installed = loadInstalledState(state_.setup.modsDir);
    if (state_.catalogLoaded) {
        if (state_.selected.empty()) {
            state_.selected = defaultSelection(state_.catalog, state_.installed, state_.includePrerelease);
        }
        recomputePlan(false);
    }
}

void App::recomputePlan(bool onlyUpdates) {
    if (!state_.catalogLoaded) {
        state_.plan = {};
        return;
    }
    state_.plan = buildPlan(state_.catalog, state_.installed, state_.selected, state_.includePrerelease, onlyUpdates);
}

int App::run(HINSTANCE inst, int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = kWndClass;
    RegisterClassExW(&wc);

    // Center a 940x680 DIP window on the primary monitor.
    const HDC screenDc = GetDC(nullptr);
    const int sysDpi = screenDc ? GetDeviceCaps(screenDc, LOGPIXELSX) : 96;
    if (screenDc) ReleaseDC(nullptr, screenDc);
    dpiScale_ = static_cast<float>(sysDpi) / 96.f;
    const int winW = static_cast<int>(940.f * dpiScale_);
    const int winH = static_cast<int>(690.f * dpiScale_);
    RECT rc{0, 0, winW, winH};
    const DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_MAXIMIZEBOX);
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    const int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
    const int px = std::max<int>(0, (sx - static_cast<int>(rc.right - rc.left)) / 2);
    const int py = std::max<int>(0, (sy - static_cast<int>(rc.bottom - rc.top)) / 2);

    hwnd_ = CreateWindowExW(0, kWndClass, L"Luz Installer & Updater", style, px, py, rc.right - rc.left,
                            rc.bottom - rc.top, nullptr, nullptr, inst, this);
    if (!hwnd_) return 1;

    // Dark title bar + Windows 11 rounded corners.
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd_, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
    const DWORD corner = 2 /* DWMWCP_ROUND */;
    DwmSetWindowAttribute(hwnd_, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &corner, sizeof(corner));

    if (!initGraphics()) return 2;

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    if (opts_.fromGame) {
        SetForegroundWindow(hwnd_);
        BringWindowToTop(hwnd_);
    }

    SetTimer(hwnd_, kTimerLivePoll, 1500, nullptr);
    startCatalogFetch();

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

bool App::initGraphics() {
    D3D_FEATURE_LEVEL fl{};
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   nullptr, 0, D3D11_SDK_VERSION, &d3d_, &fl, &d3dCtx_);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                               D3D11_SDK_VERSION, &d3d_, &fl, &d3dCtx_);
    }
    if (FAILED(hr)) return false;

    Microsoft::WRL::ComPtr<IDXGIDevice> dxgi;
    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    Microsoft::WRL::ComPtr<IDXGIFactory2> factory;
    if (FAILED(d3d_.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))))
        return false;

    RECT cr{};
    GetClientRect(hwnd_, &cr);
    width_ = std::max<UINT>(1, static_cast<UINT>(cr.right - cr.left));
    height_ = std::max<UINT>(1, static_cast<UINT>(cr.bottom - cr.top));

    DXGI_SWAP_CHAIN_DESC1 sc{};
    sc.Width = width_;
    sc.Height = height_;
    sc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sc.SampleDesc.Count = 1;
    sc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sc.BufferCount = 2;
    sc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (FAILED(factory->CreateSwapChainForHwnd(d3d_.Get(), hwnd_, &sc, nullptr, nullptr, &swap_))) return false;

    D2D1_FACTORY_OPTIONS fopts{};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &fopts,
                                 reinterpret_cast<void**>(d2d_.GetAddressOf()))))
        return false;
    if (FAILED(d2d_->CreateDevice(dxgi.Get(), &d2dDev_)) ||
        FAILED(d2dDev_->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc_)))
        return false;

    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory1),
                                   reinterpret_cast<IUnknown**>(dw_.GetAddressOf()))))
        return false;

    resizeSwapChain(width_, height_);
    return renderer_.init(d2d_.Get(), dw_.Get());
}

void App::resizeSwapChain(UINT w, UINT h) {
    if (!swap_ || !dc_ || w == 0 || h == 0) return;
    width_ = w;
    height_ = h;
    dc_->SetTarget(nullptr);
    target_.Reset();
    swap_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
    Microsoft::WRL::ComPtr<IDXGISurface> surf;
    if (SUCCEEDED(swap_->GetBuffer(0, IID_PPV_ARGS(&surf)))) {
        const float dpi = 96.f * dpiScale_;
        D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), dpi, dpi);
        if (SUCCEEDED(dc_->CreateBitmapFromDxgiSurface(surf.Get(), &props, &target_))) {
            dc_->SetTarget(target_.Get());
            dc_->SetDpi(dpi, dpi);
        }
    }
}

void App::render() {
    if (!dc_ || !target_) return;
    dc_->BeginDraw();
    dc_->SetTransform(D2D1::Matrix3x2F::Identity());
    const float lw = static_cast<float>(width_) / dpiScale_;
    const float lh = static_cast<float>(height_) / dpiScale_;
    renderer_.paint(dc_.Get(), lw, lh, state_, hits_);
    const HRESULT hr = dc_->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) {
        renderer_.drop();
        initGraphics();
        return;
    }
    swap_->Present(1, 0);
}

void App::updateHover(float x, float y) {
    HitKind newK = HitKind::None;
    std::string newId;
    for (auto it = hits_.rbegin(); it != hits_.rend(); ++it) {
        if (it->enabled && ptInRect(it->rect, x, y)) {
            newK = it->kind;
            newId = it->id;
            break;
        }
    }
    if (newK != state_.hoverKind || newId != state_.hoverId) {
        state_.hoverKind = newK;
        state_.hoverId = newId;
        SetCursor(LoadCursorW(nullptr, newK != HitKind::None ? IDC_HAND : IDC_ARROW));
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void App::startCatalogFetch() {
    if (state_.catalogLoading) return;
    state_.catalogLoading = true;
    state_.catalogError.clear();
    InvalidateRect(hwnd_, nullptr, FALSE);

    const std::wstring overrideUrl = opts_.catalogOverride;
    const HWND hwnd = hwnd_;
    std::thread([this, overrideUrl, hwnd]() {
        Catalog cat;
        std::string raw, err;
        const bool ok = fetchCatalog(cat, &raw, &err, overrideUrl, 7000);
        {
            std::lock_guard<std::mutex> lock(workLock_);
            fetchedOk_ = ok;
            fetchedCatalog_ = std::move(cat);
            fetchedRawCatalog_ = std::move(raw);
            fetchedErr_ = std::move(err);
        }
        PostMessageW(hwnd, WM_APP_CATALOG_DONE, 0, 0);
    }).detach();
}

void App::startPlanExecution(InstallPlan plan, bool restartGameForHook, bool autoReturnToGame) {
    if (state_.busy) return;
    state_.busy = true;
    state_.modal = ModalKind::None;
    state_.statusIsError = false;
    state_.statusIsSuccess = false;
    state_.progress = {0.02f, "download", "", ""};
    state_.statusText = state_.german ? L"Starte …" : L"Starting…";
    cancel_.store(false);
    InvalidateRect(hwnd_, nullptr, FALSE);

    const DetectedSetup setup = state_.setup;
    const LiveGame live = state_.liveGame;
    InstalledState instCopy = state_.installed;
    const bool de = state_.german;
    const HWND hwnd = hwnd_;

    std::thread([this, plan = std::move(plan), setup, live, instCopy, restartGameForHook, autoReturnToGame, de, hwnd]() mutable {
        bool restarted = false;
        EngineResult res;

        auto postProg = [&](const EngineProgress& p) {
            {
                std::lock_guard<std::mutex> lock(workLock_);
                sharedProgress_ = p;
            }
            PostMessageW(hwnd, WM_APP_PROGRESS, 0, 0);
        };

        if (restartGameForHook && live.running) {
            postProg({0.05f, "close", "VODKA", de ? "Schließe VODKA sauber …" : "Closing VODKA cleanly…"});
            if (!requestCleanExitAndWait(live, 15000)) {
                res.ok = false;
                res.error = de ? "VODKA konnte nicht innerhalb von 15 s beendet werden. Bitte Spiel schließen und erneut versuchen."
                               : "VODKA did not close within 15s. Please close the game and retry.";
                {
                    std::lock_guard<std::mutex> lock(workLock_);
                    workResult_ = res;
                    workAutoReturn_ = false;
                    workRestartedGame_ = false;
                    workStagedPending_ = false;
                    workSelfUpdateStarted_ = false;
                }
                PostMessageW(hwnd, WM_APP_WORK_DONE, 0, 0);
                return;
            }
            Sleep(400);  // ensure DLL handle fully released
        }

        res = executePlan(setup, plan, instCopy, false, postProg, &cancel_);

        if (res.ok) {
            if (restartGameForHook && live.running) {
                std::string lerr;
                restarted = relaunchGame(live, setup, &lerr);
            } else if (live.running && res.touchedPlugins && !res.touchedHook) {
                triggerHotReload(live, setup.modsDir);
            }
        }

        {
            std::lock_guard<std::mutex> lock(workLock_);
            workResult_ = std::move(res);
            workAutoReturn_ = autoReturnToGame;
            workRestartedGame_ = restarted;
            workStagedPending_ = false;
            workSelfUpdateStarted_ = false;
        }
        PostMessageW(hwnd, WM_APP_WORK_DONE, 0, 0);
    }).detach();
}

void App::startStagePending(InstallPlan plan) {
    if (state_.busy) return;
    state_.busy = true;
    state_.modal = ModalKind::None;
    state_.statusIsError = false;
    state_.statusIsSuccess = false;
    state_.progress = {0.02f, "download", "", ""};
    state_.statusText = state_.german ? L"Lade Update für Spielende herunter …" : L"Downloading update for game exit…";
    cancel_.store(false);
    InvalidateRect(hwnd_, nullptr, FALSE);

    const DetectedSetup setup = state_.setup;
    const LiveGame live = state_.liveGame;
    const HWND hwnd = hwnd_;

    std::thread([this, plan = std::move(plan), setup, live, hwnd]() {
        std::string err;
        const std::wstring stage = pendingStageDir();
        const bool ok = stagePendingPlan(
            stage, setup, plan,
            [&](const EngineProgress& p) {
                {
                    std::lock_guard<std::mutex> lock(workLock_);
                    sharedProgress_ = p;
                }
                PostMessageW(hwnd, WM_APP_PROGRESS, 0, 0);
            },
            &cancel_, &err);
        EngineResult res;
        res.ok = ok;
        res.error = err;
        if (ok && live.running) {
            if (!spawnPendingWaiter(live.pid, stage)) {
                res.ok = false;
                res.error = "Could not start background apply waiter";
            }
        }
        {
            std::lock_guard<std::mutex> lock(workLock_);
            workResult_ = std::move(res);
            workAutoReturn_ = state_.fromGame;
            workRestartedGame_ = false;
            workStagedPending_ = ok;
            workSelfUpdateStarted_ = false;
        }
        PostMessageW(hwnd, WM_APP_WORK_DONE, 0, 0);
    }).detach();
}

void App::startInstallerSelfUpdate() {
    if (state_.busy || !state_.selfUpdateAvailable) return;
    state_.busy = true;
    state_.statusIsError = false;
    state_.statusIsSuccess = false;
    state_.progress = {0.02f, "download", "Luz Installer", state_.selfUpdateVersion};
    state_.statusText = state_.german ? L"Lade neuen Luz Installer …" : L"Downloading new Luz Installer…";
    InvalidateRect(hwnd_, nullptr, FALSE);

    const std::wstring url = utf8ToWide(state_.selfUpdateUrl);
    const std::string sha = state_.selfUpdateSha;
    const HWND hwnd = hwnd_;

    std::thread([this, url, sha, hwnd]() {
        std::string err;
        const bool ok = startSelfUpdate(
            url, sha,
            [&](uint64_t got, uint64_t tot) {
                EngineProgress p;
                p.fraction = tot > 0 ? static_cast<float>(got) / static_cast<float>(tot) : 0.5f;
                p.stage = "download";
                p.component = "Luz Installer";
                {
                    std::lock_guard<std::mutex> lock(workLock_);
                    sharedProgress_ = p;
                }
                PostMessageW(hwnd, WM_APP_PROGRESS, 0, 0);
            },
            &cancel_, &err);
        EngineResult res;
        res.ok = ok;
        res.error = err;
        {
            std::lock_guard<std::mutex> lock(workLock_);
            workResult_ = std::move(res);
            workSelfUpdateStarted_ = ok;
            workAutoReturn_ = false;
            workRestartedGame_ = false;
            workStagedPending_ = false;
        }
        PostMessageW(hwnd, WM_APP_WORK_DONE, 0, 0);
    }).detach();
}

std::wstring App::pickFolder(const wchar_t* title, const std::wstring& initial) {
    Microsoft::WRL::ComPtr<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return {};
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
    dlg->SetTitle(title);
    if (!initial.empty()) {
        Microsoft::WRL::ComPtr<IShellItem> folder;
        if (SUCCEEDED(SHCreateItemFromParsingName(initial.c_str(), nullptr, IID_PPV_ARGS(&folder))))
            dlg->SetFolder(folder.Get());
    }
    if (FAILED(dlg->Show(hwnd_))) return {};
    Microsoft::WRL::ComPtr<IShellItem> item;
    if (FAILED(dlg->GetResult(&item))) return {};
    PWSTR path = nullptr;
    if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) || !path) return {};
    std::wstring res(path);
    CoTaskMemFree(path);
    return res;
}

std::wstring App::pickVodkaExe(const std::wstring& initial) {
    Microsoft::WRL::ComPtr<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return {};
    COMDLG_FILTERSPEC filter[] = {{L"VODKA Runner (vodka.exe)", L"vodka.exe"}, {L"Executables (*.exe)", L"*.exe"}};
    dlg->SetFileTypes(2, filter);
    dlg->SetTitle(state_.german ? L"vodka.exe auswählen" : L"Select vodka.exe");
    if (!initial.empty()) {
        const size_t cut = initial.find_last_of(L"\\/");
        const std::wstring dir = cut == std::wstring::npos ? initial : initial.substr(0, cut);
        Microsoft::WRL::ComPtr<IShellItem> folder;
        if (SUCCEEDED(SHCreateItemFromParsingName(dir.c_str(), nullptr, IID_PPV_ARGS(&folder))))
            dlg->SetFolder(folder.Get());
    }
    if (FAILED(dlg->Show(hwnd_))) return {};
    Microsoft::WRL::ComPtr<IShellItem> item;
    if (FAILED(dlg->GetResult(&item))) return {};
    PWSTR path = nullptr;
    if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) || !path) return {};
    std::wstring res(path);
    CoTaskMemFree(path);
    return res;
}

void App::onClick(float x, float y) {
    HitTarget hit;
    bool found = false;
    for (auto it = hits_.rbegin(); it != hits_.rend(); ++it) {
        if (it->enabled && ptInRect(it->rect, x, y)) {
            hit = *it;
            found = true;
            break;
        }
    }
    if (!found) return;

    switch (hit.kind) {
    case HitKind::ToggleLang:
        state_.german = !state_.german;
        persistConfig();
        break;
    case HitKind::ToggleChannel:
        state_.includePrerelease = !state_.includePrerelease;
        persistConfig();
        recomputePlan(false);
        break;
    case HitKind::RefreshCatalog:
        startCatalogFetch();
        break;
    case HitKind::RescanPaths:
        state_.setup = detectVodkaSetup(nullptr, L"");
        persistConfig();
        refreshLiveAndInstalled();
        state_.statusText = state_.german ? L"VODKA-Pfade neu erkannt." : L"VODKA paths re-detected.";
        state_.statusIsError = false;
        state_.statusIsSuccess = true;
        break;
    case HitKind::ChangeVodka: {
        const std::wstring picked = pickVodkaExe(state_.setup.vodkaExe);
        if (!picked.empty()) {
            state_.setup.vodkaExe = picked;
            state_.setup.modsDir.clear();  // re-derive modsDir from new VODKA folder
            refreshSetupStatus(state_.setup);
            persistConfig();
            refreshLiveAndInstalled();
        }
        break;
    }
    case HitKind::ChangeGame: {
        const std::wstring picked =
            pickFolder(state_.german ? L"GTA-VI-Spielordner wählen" : L"Select GTA VI game folder", state_.setup.gameDir);
        if (!picked.empty()) {
            state_.setup.gameDir = picked;
            state_.setup.gameExe.clear();
            refreshSetupStatus(state_.setup);
            persistConfig();
        }
        break;
    }
    case HitKind::ChangeMods: {
        const std::wstring picked =
            pickFolder(state_.german ? L"VODKA mods-Ordner wählen" : L"Select VODKA mods folder", state_.setup.modsDir);
        if (!picked.empty()) {
            state_.setup.modsDir = picked;
            refreshSetupStatus(state_.setup);
            persistConfig();
            refreshLiveAndInstalled();
        }
        break;
    }
    case HitKind::ToggleComponent: {
        if (state_.selected.count(hit.id)) {
            const auto deps = dependentsOf(state_.catalog, hit.id, state_.selected, state_.includePrerelease);
            if (!deps.empty()) {
                state_.modal = ModalKind::UninstallDependentsConfirm;
                state_.modalTargetId = hit.id;
                state_.modalDependentNames.clear();
                for (const auto& d : deps) {
                    const auto* cc = state_.catalog.find(d);
                    state_.modalDependentNames.push_back(cc ? cc->name : d);
                }
            } else {
                state_.selected.erase(hit.id);
                recomputePlan(false);
            }
        } else {
            selectWithDependencies(state_.catalog, hit.id, state_.selected, state_.includePrerelease);
            recomputePlan(false);
        }
        break;
    }
    case HitKind::ComponentQuickAction: {
        // Install or update this single component (+ required dependencies if missing/outdated).
        std::set<std::string> desired;
        for (const auto& ic : state_.installed.components) desired.insert(ic.id);
        selectWithDependencies(state_.catalog, hit.id, desired, state_.includePrerelease);
        state_.selected = desired;
        InstallPlan singlePlan = buildPlan(state_.catalog, state_.installed, desired, state_.includePrerelease, false);
        // Filter to target + its dependencies only so unrelated updates stay untouched.
        const auto needed = dependenciesOf(state_.catalog, hit.id, state_.includePrerelease);
        std::set<std::string> allow(needed.begin(), needed.end());
        allow.insert(hit.id);
        InstallPlan filtered;
        for (const auto& st : singlePlan.steps) {
            if (allow.count(st.id)) {
                filtered.steps.push_back(st);
                filtered.requiresRestart |= st.restartRequired;
                filtered.totalDownloadBytes += st.release ? st.release->size : 0;
            }
        }
        filtered.canHotReload = !filtered.steps.empty() && !filtered.requiresRestart;
        if (filtered.steps.empty()) break;
        if (filtered.requiresRestart && state_.liveGame.running) {
            pendingModalPlan_ = std::move(filtered);
            state_.modal = ModalKind::HookRestartConfirm;
        } else {
            startPlanExecution(std::move(filtered), false, false);
        }
        break;
    }
    case HitKind::ToggleDesktopShortcut:
        state_.desktopShortcut = !state_.desktopShortcut;
        persistConfig();
        if (!opts_.noSelfInstall) ensureSelfInstalled(state_.desktopShortcut, nullptr);
        break;
    case HitKind::PrimaryAction:
        if (state_.plan.steps.empty() || !state_.plan.error.empty()) break;
        if (state_.plan.requiresRestart && state_.liveGame.running) {
            pendingModalPlan_ = state_.plan;
            state_.modal = ModalKind::HookRestartConfirm;
        } else {
            startPlanExecution(state_.plan, false, state_.fromGame);
        }
        break;
    case HitKind::LaunchOrReturn:
        if (state_.liveGame.running) {
            focusGameWindow(state_.liveGame);
            if (state_.fromGame) PostQuitMessage(0);
        } else {
            std::string err;
            if (launchGame(state_.setup, &err)) {
                state_.statusText = state_.german ? L"GTA VI (VODKA) wird gestartet …" : L"Launching GTA VI (VODKA)…";
                state_.statusIsSuccess = true;
                state_.statusIsError = false;
            } else {
                state_.statusText = utf8ToWide(err);
                state_.statusIsError = true;
            }
        }
        break;
    case HitKind::SelfUpdateNow:
        startInstallerSelfUpdate();
        break;
    case HitKind::ModalRestartNow:
        startPlanExecution(pendingModalPlan_, true, false);
        break;
    case HitKind::ModalApplyOnExit:
        startStagePending(pendingModalPlan_);
        break;
    case HitKind::ModalConfirmRemove:
        deselectWithDependents(state_.catalog, state_.modalTargetId, state_.selected, state_.includePrerelease);
        state_.modal = ModalKind::None;
        recomputePlan(false);
        break;
    case HitKind::ModalCancel:
        state_.modal = ModalKind::None;
        break;
    default: break;
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

LRESULT CALLBACK App::wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    App* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = static_cast<App*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    return self ? self->handleMsg(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT App::handleMsg(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        resizeSwapChain(LOWORD(lp), HIWORD(lp));
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED: {
        dpiScale_ = static_cast<float>(HIWORD(wp)) / 96.f;
        const auto* r = reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd_, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd_, &ps);
        render();
        EndPaint(hwnd_, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        updateHover(static_cast<float>(GET_X_LPARAM(lp)) / dpiScale_,
                    static_cast<float>(GET_Y_LPARAM(lp)) / dpiScale_);
        return 0;
    case WM_LBUTTONUP:
        onClick(static_cast<float>(GET_X_LPARAM(lp)) / dpiScale_, static_cast<float>(GET_Y_LPARAM(lp)) / dpiScale_);
        return 0;
    case WM_TIMER:
        if (wp == kTimerAutoClose) {
            KillTimer(hwnd_, kTimerAutoClose);
            if (state_.liveGame.running) focusGameWindow(state_.liveGame);
            DestroyWindow(hwnd_);
        } else if (wp == kTimerLivePoll && !state_.busy) {
            const bool wasRunning = state_.liveGame.running;
            state_.liveGame = findLiveGame(state_.setup.modsDir, opts_.gamePid);
            if (wasRunning != state_.liveGame.running) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        return 0;
    case WM_APP_CATALOG_DONE: {
        state_.catalogLoading = false;
        {
            std::lock_guard<std::mutex> lock(workLock_);
            if (fetchedOk_) {
                state_.catalog = std::move(fetchedCatalog_);
                state_.catalogLoaded = true;
                state_.catalogError.clear();
                if (!state_.setup.modsDir.empty()) saveUpdateCache(state_.setup.modsDir + L"\\Luz", fetchedRawCatalog_);
            } else {
                state_.catalogError = fetchedErr_.empty() ? "Catalog unreachable" : fetchedErr_;
            }
        }
        if (state_.catalogLoaded) {
            // Check installer self-update.
            if (const CatalogComponent* ic = state_.catalog.find("installer")) {
                if (const ComponentRelease* rel = ic->latestRelease(state_.includePrerelease)) {
                    if (isNewerVersion(rel->version, kInstallerVersion)) {
                        state_.selfUpdateAvailable = true;
                        state_.selfUpdateVersion = rel->version;
                        state_.selfUpdateUrl = rel->downloadUrl;
                        state_.selfUpdateSha = rel->sha256;
                    }
                }
            }
            state_.selected = defaultSelection(state_.catalog, state_.installed, state_.includePrerelease);
            recomputePlan(false);

            // Auto-update mode when launched from in-game Luz F3 -> "Update now"!
            if (opts_.autoUpdate && !state_.busy) {
                opts_.autoUpdate = false;  // trigger once
                InstallPlan upPlan = buildPlan(state_.catalog, state_.installed, state_.selected,
                                               state_.includePrerelease, true);
                if (!upPlan.steps.empty() && upPlan.error.empty()) {
                    if (upPlan.requiresRestart && state_.liveGame.running) {
                        pendingModalPlan_ = std::move(upPlan);
                        state_.modal = ModalKind::HookRestartConfirm;
                    } else {
                        startPlanExecution(std::move(upPlan), false, true);
                    }
                } else {
                    state_.statusText = state_.german ? L"Alle Komponenten sind bereits aktuell."
                                                      : L"All components are already up to date.";
                    state_.statusIsSuccess = true;
                }
            }
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    }
    case WM_APP_PROGRESS: {
        EngineProgress p;
        {
            std::lock_guard<std::mutex> lock(workLock_);
            p = sharedProgress_;
        }
        state_.progress = p;
        const bool de = state_.german;
        if (p.stage == "download")
            state_.statusText = (de ? L"Lade " : L"Downloading ") + utf8ToWide(p.component) + L" " +
                                utf8ToWide(p.detail) + L" …";
        else if (p.stage == "verify")
            state_.statusText = (de ? L"Prüfe SHA-256: " : L"Verifying SHA-256: ") + utf8ToWide(p.component) + L" …";
        else if (p.stage == "migrate")
            state_.statusText = de ? L"Prüfe Konflikte & sichere Altdateien …" : L"Checking legacy conflicts…";
        else if (p.stage == "extract")
            state_.statusText = (de ? L"Installiere " : L"Installing ") + utf8ToWide(p.component) + L" " +
                                utf8ToWide(p.detail) + L" …";
        else if (p.stage == "uninstall")
            state_.statusText = (de ? L"Entferne " : L"Removing ") + utf8ToWide(p.component) + L" …";
        else if (p.stage == "close")
            state_.statusText = utf8ToWide(p.detail);
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    }
    case WM_APP_WORK_DONE: {
        state_.busy = false;
        EngineResult res;
        bool autoReturn = false, restarted = false, staged = false, selfUp = false;
        {
            std::lock_guard<std::mutex> lock(workLock_);
            res = std::move(workResult_);
            autoReturn = workAutoReturn_;
            restarted = workRestartedGame_;
            staged = workStagedPending_;
            selfUp = workSelfUpdateStarted_;
        }
        if (selfUp && res.ok) {
            DestroyWindow(hwnd_);
            return 0;
        }
        refreshSetupStatus(state_.setup);
        refreshLiveAndInstalled();
        if (res.ok) {
            state_.statusIsError = false;
            state_.statusIsSuccess = true;
            state_.progress.fraction = 1.0f;
            if (staged) {
                state_.statusText =
                    state_.german
                        ? L"Update vorgemerkt — wird automatisch angewendet, sobald GTA VI beendet wird."
                        : L"Update staged — will apply automatically when GTA VI closes.";
            } else if (restarted) {
                state_.statusText = state_.german ? L"Aktualisiert & GTA VI (VODKA) neu gestartet ✓"
                                                  : L"Updated & relaunched GTA VI (VODKA) ✓";
            } else if (state_.liveGame.running && res.touchedPlugins && !res.touchedHook) {
                state_.statusText = state_.german ? L"Aktualisiert & im Spiel per Hot-Reload neu geladen ✓"
                                                  : L"Updated & hot-reloaded in game ✓";
            } else {
                state_.statusText = state_.german ? L"Erfolgreich installiert / aktualisiert ✓"
                                                  : L"Installed / updated successfully ✓";
            }
            if (autoReturn && state_.liveGame.running) {
                SetTimer(hwnd_, kTimerAutoClose, 1300, nullptr);
            }
        } else {
            state_.statusIsError = true;
            state_.statusIsSuccess = false;
            state_.statusText = utf8ToWide(res.error);
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    }
    case WM_DESTROY:
        cancel_.store(true);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd_, msg, wp, lp);
    }
}

}  // namespace luz::inst::ui
