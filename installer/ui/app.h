// Native Win32 + Direct2D 1.1 interactive application host for LuzInstaller.
#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dwrite_1.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "renderer.h"

namespace luz::inst::ui {

struct LaunchOptions {
    bool fromGame = false;
    bool autoUpdate = false;
    bool noSelfInstall = false;
    uint32_t gamePid = 0;
    std::wstring modsOverride;
    std::wstring catalogOverride;
};

class App {
public:
    explicit App(LaunchOptions opts);
    ~App();

    int run(HINSTANCE inst, int nCmdShow);

private:
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handleMsg(UINT msg, WPARAM wp, LPARAM lp);

    bool initGraphics();
    void resizeSwapChain(UINT w, UINT h);
    void render();
    void updateHover(float x, float y);
    void onClick(float x, float y);

    void refreshLiveAndInstalled();
    void recomputePlan(bool onlyUpdates = false);
    void startCatalogFetch();
    void startPlanExecution(InstallPlan plan, bool restartGameForHook, bool autoReturnToGame);
    void startStagePending(InstallPlan plan);
    void startInstallerSelfUpdate();
    void persistConfig();

    std::wstring pickFolder(const wchar_t* title, const std::wstring& initial);
    std::wstring pickVodkaExe(const std::wstring& initial);

    LaunchOptions opts_;
    HWND hwnd_ = nullptr;
    float dpiScale_ = 1.0f;
    UINT width_ = 0, height_ = 0;

    Microsoft::WRL::ComPtr<ID3D11Device> d3d_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3dCtx_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_;
    Microsoft::WRL::ComPtr<ID2D1Factory1> d2d_;
    Microsoft::WRL::ComPtr<ID2D1Device> d2dDev_;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> dc_;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> target_;
    Microsoft::WRL::ComPtr<IDWriteFactory1> dw_;

    Renderer renderer_;
    UiState state_;
    std::vector<HitTarget> hits_;
    InstallPlan pendingModalPlan_;

    std::mutex workLock_;
    std::atomic<bool> cancel_{false};
    EngineProgress sharedProgress_;
    Catalog fetchedCatalog_;
    std::string fetchedRawCatalog_;
    std::string fetchedErr_;
    bool fetchedOk_ = false;
    EngineResult workResult_;
    bool workAutoReturn_ = false;
    bool workRestartedGame_ = false;
    bool workStagedPending_ = false;
    bool workSelfUpdateStarted_ = false;
};

}  // namespace luz::inst::ui
