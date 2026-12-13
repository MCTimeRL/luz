// LuzMenu's card: the Luz card (luzui) with tabs of game features. The live status at the top (character, health,
// wanted stars, cash), tabs with icons, rows in short sections, and under the list what the chosen row does, with a
// preview where one helps.
//
// Values are sliders over a range, not fixed steps: 4 and 6 move them (faster while held), digits type one, Del puts
// the game's own value back (a fine tick on the slider shows where it is). Live values (health, stamina, the wanted
// level, the vitals) show the game's, and 5 pins one: the script thread holds it there.
//
// Runs on luzui's render thread. It never calls the game: values go to Shared::want and Shared::pinned (the script
// thread applies them), one-off actions to Shared::post, and what the game shows comes back as Shared's snapshot.
#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "menu/player.h"
#include "menu/vehicles.h"
#include "ui/cardlock.h"
#include "ui/kit.h"
#include "ui/overlay.h"

namespace luz::menu {

// Char: a digit, '.' or ',' typed (its character in VK). Erase: one typed character back. Cancel: drop what was
// typed. Default: the game's value back (Del).
enum class Key { Open, Up, Down, Left, Right, Select, Back, Capture, TabPrev, TabNext, Char, Erase, Cancel, Default };

class MenuScreen final : public ui::Painter {
public:
    // DIR: mods\Luz (LuzMenu keeps settings\LuzMenu.ini there). HOST_VERSION: "0.1.0" or "".
    MenuScreen(std::wstring dir, std::wstring hostName, std::wstring hostVersion, Shared* shared);

    // From the keyboard handler: any thread.
    void key(Key k, int vk = 0);
    // A navigation key held down (Up, Down, Left, Right) or let go (Key::Open: none). LuzHook reports a key once
    // when it goes down, so the card repeats it itself while it is held: after 0.35 s, then every 45 ms.
    void hold(Key k) { held_ = static_cast<int>(k); }
    bool open() const { return want_; }
    bool capturing() const { return capturing_; }
    bool typing() const { return typing_; }
    int openKey() const { return openVk_; }
    std::wstring iniPath() const { return ini_; }

    bool active() override;
    void tick(double t) override;
    void paint(ui::Gfx& g, float w, float h, double t) override;
    void onStop() override { notices_.stop(); }
    void onDeviceLost() override { kit_.drop(); }

private:
    // Toggle, Choice, Slider: a feature (or a setting on the Settings tab). Live: a live value, as a slider. Stars:
    // the wanted level (live) or the highest one (a feature). Page: opens a page of rows. Pick: one of a list that
    // only the card keeps (a look or part for the vehicle you are in, the vehicle to spawn).
    enum class Kind { Control, Header, Toggle, Choice, Slider, Live, Stars, Action, Value, KeyBind, Reset, Page, Pick, Catalog, More, Filter, Inventory, Destination };
    enum class Pick { Look, Part, Group };
    struct Row {
        Kind kind = Kind::Header;
        std::wstring label, help, note;  // English; NOTE: a side effect, shown in amber
        int feature = -1;                // Toggle, Choice, Slider, Stars: which feature
        int live = -1;                   // Live, Stars: which live value
        bool settable = true;            // Live: 4 and 6 change it (false: it can only be pinned)
        Act act = Act::Heal;             // Action
        int page = -1;                   // Page: which
        Pick pick = Pick::Look;          // Pick: of what
        int slot = -1;                   // Pick (Look, Part): which slot
        std::string setting;             // Choice, KeyBind, Toggle on the settings tab: "section.key"
        std::vector<std::wstring> options;
        std::vector<std::string> values;  // Choice on a settings tab: what each option writes (empty: the language's)
        int last = -1;                   // Slider, Stars: the value 5 switches back to from the game's
        float knob = 0, shown = 0;
    };
    struct Tab {
        std::wstring name;
        ui::Icon icon;
        std::vector<Row> rows;
    };

    std::wstring tr(const std::wstring& en) const;
    void buildTabs();
    void loadIni(bool atStart);
    void watchIni(double t);
    void noteOwnWrite();
    std::vector<Row>& rows();
    bool selectable(const Row& r) const;
    void moveSel(int dir);
    void onKey(Key k, int vk, double t);
    void change(Row& r, int dir, double t);
    void select(Row& r, double t);
    void toDefault(Row& r, double t);
    void commitTyped(Row& r, double t);
    bool typeable(const Row& r) const;
    void setFeature(int f, int v);
    void setLive(int l, int v, double t);
    void pin(int l, int v);
    void setSetting(const Row& r, const std::string& v);
    Range rangeOf(const Row& r) const;
    int rowValue(const Row& r, double t) const;
    bool rowActive(const Row& r) const;
    // Whether the game keeps vitals for the player now: VI_GET_PED_VITAL gives -1 for a vital slot that isn't set
    // up (in VODKA, all six), and the page row then stays closed.
    bool vitalsKnown() const;
    std::wstring valueText(const Row& r, int v) const;
    int pickCount(const Row& r) const;
    int pickValue(const Row& r) const;   // -1: none chosen yet
    std::wstring pickName(const Row& r, int v) const;
    void setPick(Row& r, int v);
    bool vehicleRow(const Row& r) const;  // acts on the vehicle you are in
    void say(const std::wstring& text, ui::Tone tone, double t);
    void writeIni(const std::string& key, const std::string& v);
    void paintCard(ui::Gfx& g, float w, float h, double t, double dt);
    void paintStatus(ui::Gfx& g, const ui::Card& c);
    void paintTabs(ui::Gfx& g, const ui::Card& c, double t);
    void paintPreview(ui::Gfx& g, const ui::Card& c, const Row& r, double t);
    void pinMark(ui::Gfx& g, float right, float cy, bool hl);
    void stars(ui::Gfx& g, float right, float cy, int lit, float size, float alpha, bool onLight, int mark = -1);
    void bar(ui::Gfx& g, float x, float cy, float w, float h, float v, D2D1_COLOR_F fill, D2D1_COLOR_F track);
    // The HUD (hud.cpp): small displays at the right edge while the card is closed, each switched on the HUD tab.
    void paintHud(ui::Gfx& g, float w, float h, double t, float alpha);
    void trackWanted(double t);
    bool hudOn() const { return hud_.speed || hud_.coords || hud_.fps || hud_.wanted || hud_.pins || hud_.vitals; }

    // Fixed at start.
    std::wstring dir_, ini_, hostName_, hostVersion_;
    Shared* shared_;

    // Between threads.
    std::atomic<bool> want_{false}, capturing_{false}, typing_{false}, pending_{false};
    std::atomic<int> openVk_{VK_F2};
    std::atomic<int> held_{static_cast<int>(Key::Open)};
    int heldSeen_ = static_cast<int>(Key::Open);  // render thread: the held key it is repeating, since HELD_AT
    double heldAt_ = 0, nextRepeat_ = 0;
    std::mutex keysLock_;
    std::vector<std::pair<Key, int>> keys_;

    // Render thread.
    std::string lang_ = "en", langSetting_ = "auto";
    bool restore_ = true;
    struct HudConfig {
        bool speed = false, coords = false, fps = false, wanted = false, pins = false;
        bool vitals = false, vehiclesOnly = false;
        int dial = 0;
        int unit = 0;   // 0 km/h, 1 mph
        int place = 0;  // 0 top, 1 middle, 2 bottom
        int size = 1;   // 0 small, 1 normal, 2 large
    } hud_;
    std::atomic<bool> hudAny_{false};  // hudOn(), for active() on any thread
    float hudShown_ = 0;
    double speedFrameAt_ = -1, speedDigitsAt_ = -1;
    float displaySpeed_ = 0;
    int speedDigits_ = 0;
    bool speedMph_ = false, speedDriving_ = false;
    float fpsHistory_[24]{};
    double fpsSampleAt_ = -1;
    int wantedSeen_ = 0;
    double wantedSince_ = -1, escapedAt_ = -10, escapedAfter_ = 0;
    std::vector<Tab> tabs_, pages_;
    int tab_ = 0, sel_ = 1;
    int page_ = -1, pageSel_ = 0;  // the page open (-1: the tab's list), and the row that opened it
    Snapshot snap_;
    int edited_[kLiveCount] = {};        // a live value set from the card, shown until the game's catches up
    double editedAt_[kLiveCount] = {};
    std::wstring typed_;
    Key lastNudge_ = Key::Open;
    int nudgeRow_ = -1, nudges_ = 0;
    double nudgeAt_ = -10;
    std::wstring status_;
    ui::Tone statusTone_{};
    double statusAt_ = -10;
    ui::Notices notices_;
    double nextLook_ = 0;
    ULONGLONG lookTime_ = 0;
    long long cashBefore_ = -1, cashAfter_ = -1;
    // The vehicle tab: looks and parts set on the vehicle you are in (the game can't read them back), and the
    // vehicle to spawn.
    int lookSel_[kLookSlots], partSel_[kPartSlots];
    uint32_t lookVehicle_ = 0;
    int spawnGroup_ = 0;
    bool mouseHeld_ = true;
    Location saved_[5]{};
    Location destination(const Row& r) const;
    void saveSpot(int slot, bool clear, double t);
    int inventoryFilter_ = 0;
    std::bitset<256> starred_;
    void switchTab(int index, double t);
    std::wstring filterName(int index) const;
    void refreshInventory(int focus = -1);
    int previewId_ = -1;
    double previewAt_ = -1;
    void showModels(size_t count = 7);
    bool spawnGetIn_ = true;
    bool isOpen_ = false;
    float amount_ = 0;
    double openedAt_ = 0, last_ = 0, pageAt_ = -10;
    int pageDir_ = 1;
    ui::ListMotion list_;
    double nextWatch_ = 0;
    ULONGLONG iniTime_ = 0;

    ui::Kit kit_;
    ui::CardLock cardLock_{2};
};

}  // namespace luz::menu
