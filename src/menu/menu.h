// LuzMenu's card: the Luz card (luzui) with tabs of game features. The live status at the top (character, health,
// wanted stars, cash), tabs with icons, rows in short sections, and under the list what the chosen row does, with a
// preview where one helps (the stars, the run speed, the cash before and after).
//
// Runs on luzui's render thread. It never calls the game: switches go to Shared::want (the script thread applies
// them), actions to Shared::post, and what the game shows comes back as Shared's snapshot.
#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "menu/player.h"
#include "ui/cardlock.h"
#include "ui/kit.h"
#include "ui/overlay.h"

namespace luz::menu {

enum class Key { Open, Up, Down, Left, Right, Select, Back, Capture, TabPrev, TabNext };

class MenuScreen final : public ui::Painter {
public:
    // DIR: the mods folder (LuzMenu keeps LuzMenu\LuzMenu.ini there). HOST_VERSION: "0.7.0" or "".
    MenuScreen(std::wstring dir, std::wstring hostName, std::wstring hostVersion, Shared* shared);

    // From the keyboard handler: any thread.
    void key(Key k, int vk = 0);
    bool open() const { return want_; }
    bool capturing() const { return capturing_; }
    int openKey() const { return openVk_; }
    std::wstring iniPath() const { return ini_; }

    bool active() override;
    void tick(double t) override;
    void paint(ui::Gfx& g, float w, float h, double t) override;
    void onDeviceLost() override { kit_.drop(); }

private:
    enum class Kind { Header, Toggle, Steps, Stars, Action, Value, Choice, KeyBind, Reset };
    struct Row {
        Kind kind = Kind::Header;
        std::wstring label, help, note;  // English; NOTE: a side effect, shown in amber
        int feature = -1;                // Toggle, Steps: which feature
        Act act = Act::Heal;             // Action
        std::string setting;             // Choice, KeyBind, Toggle on the settings tab: "section.key"
        std::vector<std::wstring> options;
        float knob = 0, shown = 0;
    };
    struct Tab {
        std::wstring name;
        wchar_t icon;
        std::vector<Row> rows;
    };

    std::wstring tr(const std::wstring& en) const;
    void buildTabs();
    void loadIni(bool atStart);
    void watchIni(double t);
    void noteOwnWrite();
    bool selectable(const Row& r) const;
    void moveSel(int dir);
    void onKey(Key k, int vk, double t);
    void change(Row& r, int dir, double t);
    void setFeature(int f, int v);
    void setSetting(const Row& r, const std::string& v);
    std::string settingValue(const Row& r) const;
    int rowValue(const Row& r) const;
    bool rowActive(const Row& r) const;
    void say(const std::wstring& text, D2D1_COLOR_F color, double t);
    void paintCard(ui::Gfx& g, float w, float h, double t, double dt);
    void paintStatus(ui::Gfx& g, const ui::Card& c);
    void paintTabs(ui::Gfx& g, const ui::Card& c, double t);
    void paintPreview(ui::Gfx& g, const ui::Card& c, const Row& r);
    void stars(ui::Gfx& g, float right, float cy, int lit, float size, float alpha, bool onLight);
    void bar(ui::Gfx& g, float x, float cy, float w, float h, float v, D2D1_COLOR_F fill, D2D1_COLOR_F track);

    // Fixed at start.
    std::wstring dir_, ini_, hostName_, hostVersion_;
    Shared* shared_;

    // Between threads.
    std::atomic<bool> want_{false}, capturing_{false}, pending_{false};
    std::atomic<int> openVk_{VK_F2};
    std::mutex keysLock_;
    std::vector<std::pair<Key, int>> keys_;

    // Render thread.
    std::string lang_ = "en", langSetting_ = "auto";
    bool restore_ = true;
    std::vector<Tab> tabs_;
    int tab_ = 0, sel_ = 1;
    Snapshot snap_;
    int pendingWanted_ = -1;
    double pendingWantedAt_ = -10;
    std::wstring status_;
    D2D1_COLOR_F statusColor_{};
    double statusAt_ = -10;
    std::wstring toastTitle_, toastSub_;
    double toastAt_ = -10;
    long long cashBefore_ = -1, cashAfter_ = -1;
    float healthBefore_ = -1;
    bool isOpen_ = false;
    float amount_ = 0;
    double openedAt_ = 0, last_ = 0, pageAt_ = -10;
    int pageDir_ = 1;
    float tabScroll_ = 0;
    ui::ListMotion list_;
    double nextWatch_ = 0;
    ULONGLONG iniTime_ = 0;

    ui::Kit kit_;
    ui::CardLock cardLock_{2};
};

}  // namespace luz::menu
