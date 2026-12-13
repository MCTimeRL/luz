// Direct2D 1.1 + DirectWrite UI renderer for LuzInstaller (shared by live Win32 app and offscreen installershot test).
#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <dwrite_1.h>
#include <wrl/client.h>

#include <set>
#include <string>
#include <vector>

#include "core/catalog.h"
#include "core/deps.h"
#include "core/detect.h"
#include "core/engine.h"
#include "core/game_bridge.h"

namespace luz::inst::ui {

enum class HitKind {
    None,
    ToggleLang,
    ToggleChannel,
    RefreshCatalog,
    RescanPaths,
    ChangeVodka,
    ChangeGame,
    ChangeMods,
    ToggleComponent,
    ComponentQuickAction,
    ToggleDesktopShortcut,
    PrimaryAction,
    LaunchOrReturn,
    SelfUpdateNow,
    ModalRestartNow,
    ModalApplyOnExit,
    ModalConfirmRemove,
    ModalCancel,
};

struct HitTarget {
    D2D1_RECT_F rect{};
    HitKind kind = HitKind::None;
    std::string id;
    bool enabled = true;
};

enum class ModalKind { None, HookRestartConfirm, UninstallDependentsConfirm };

struct UiState {
    bool german = true;
    bool includePrerelease = true;
    bool desktopShortcut = false;
    bool fromGame = false;
    bool autoUpdateMode = false;

    DetectedSetup setup;
    LiveGame liveGame;
    Catalog catalog;
    InstalledState installed;
    std::set<std::string> selected;
    InstallPlan plan;

    bool catalogLoading = false;
    bool catalogLoaded = false;
    std::string catalogError;

    // Self-update available?
    bool selfUpdateAvailable = false;
    std::string selfUpdateVersion;
    std::string selfUpdateUrl;
    std::string selfUpdateSha;

    // Execution progress / status
    bool busy = false;
    EngineProgress progress;
    std::wstring statusText;
    bool statusIsError = false;
    bool statusIsSuccess = false;

    // Modal state
    ModalKind modal = ModalKind::None;
    std::string modalTargetId;
    std::vector<std::string> modalDependentNames;

    // Hover / animation state
    HitKind hoverKind = HitKind::None;
    std::string hoverId;
    double timeSec = 0.0;
};

class Renderer {
public:
    bool init(ID2D1Factory1* d2d, IDWriteFactory1* dw);
    void drop();

    // Renders the full installer window at logical size (w x h) in DIPs and populates clickable hit targets.
    void paint(ID2D1DeviceContext* dc, float w, float h, const UiState& s, std::vector<HitTarget>& hits);

private:
    ID2D1SolidColorBrush* solid(ID2D1DeviceContext* dc, D2D1_COLOR_F c);
    void drawText(ID2D1DeviceContext* dc, const std::wstring& text, D2D1_RECT_F rect, float size,
                  DWRITE_FONT_WEIGHT weight, D2D1_COLOR_F color,
                  DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING, const wchar_t* family = nullptr,
                  bool ellipsis = true);
    void drawWordmark(ID2D1DeviceContext* dc, float x, float y, float width, double t);
    void drawPillButton(ID2D1DeviceContext* dc, D2D1_RECT_F r, const std::wstring& label, bool primary, bool aqua,
                        bool hovered, bool enabled, float fontSize = 13.f);

    ID2D1Factory1* d2d_ = nullptr;
    IDWriteFactory1* dw_ = nullptr;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
    Microsoft::WRL::ComPtr<ID2D1PathGeometry> wordTube_;
    Microsoft::WRL::ComPtr<ID2D1PathGeometry> wordSparks_;
    Microsoft::WRL::ComPtr<ID2D1StrokeStyle> roundStroke_;
    float wordmarkWidth_ = 0.f;
};

}  // namespace luz::inst::ui
