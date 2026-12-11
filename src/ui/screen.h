// Luz's screen: a glass card on the right of the game, in the game's night blues with Luz's pink, under the neon
// "luz". Three tabs: the mods (switch one; open its settings, from its manifest), profiles (which mods are on, applied
// at once), and Luz's own settings. A change that a plugin only takes when loaded applies at once: Luz has ViceHook
// reload the plugins (Luz too, which comes back where it was). After a game that didn't close normally, Luz offers
// to undo what was changed in it.
#pragma once
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/manifest.h"
#include "core/mods.h"
#include "core/state.h"
#include "ui/neon.h"
#include "ui/overlay.h"

namespace luz::ui {

enum class Key { Open, Up, Down, Left, Right, Switch, Back, Capture, TabPrev, TabNext, Delete, NextProfile };

class Screen final : public Painter {
public:
    // DIR: the mods folder. HOST/SELF: the hook's file and Luz's own. HOST_VERSION: "0.6.0" or "".
    Screen(std::wstring dir, std::wstring host, std::wstring self, std::wstring hostName, std::wstring hostVersion);

    // From the keyboard handler: any thread.
    void key(Key k, int vk = 0);
    bool open() const { return want_; }
    bool capturing() const { return capturing_; }
    int openKey() const { return openVk_; }
    int profileKey() const { return profileVk_; }
    // The process is ending normally (DllMain, DLL_PROCESS_DETACH at exit).
    void processExit();

    bool active() override;
    void tick(double t) override;
    void paint(Gfx& g, float w, float h, double t) override;
    void onDeviceLost() override;
    void onGameClosed() override;
    void onStop() override;

private:
    struct ModRow {
        ModFile mod;
        std::wstring name, sub, meta, desc;
        int color = 0;
        bool startedOn = false;
        bool hasManifest = false;
        Manifest manifest;
        float knob = 0;
        std::wstring error;
    };
    struct SetRow {
        bool header = false;
        bool action = false;     // a row that does something (profiles, safe start)
        std::wstring title, sub; // a header's or an action's text
        const Setting* item = nullptr;
        std::string value;
        float knob = 0, shown = 0;
        int index = -1;          // profiles: which profile (-1: "save the current mods"); safe start: 0 undo, 1 keep
    };
    enum class View { Mods, Profiles, Luz, ModSettings, Safe };
    struct KeyUse {
        int vk;
        std::wstring owner, ownerFile, what;
        std::string setting;  // the setting that holds it, "" for a fixed key
    };

    std::wstring tr(const std::wstring& en) const;
    std::wstring trm(const Manifest& m, const std::string& en) const;
    void loadLuzSettings();
    void rescan();
    void findConflicts();
    const std::pair<KeyUse, KeyUse>* conflictOf(const std::wstring& file, const std::string& setting) const;
    void showView(View v, double t, int dir);
    void buildSettings(const Manifest& m, const std::wstring& file, const std::wstring& mod);
    void buildProfiles();
    void buildSafe();
    void onKey(Key k, int vk, double t);
    void change(SetRow& r, int dir, double t);
    void write(SetRow& r, const std::string& before, double t);
    void switchMod(ModRow& r, bool on, double t);
    void applyProfile(int i, double t);
    void moveSel(int dir);
    void scheduleReload(double t);
    void reloadNow(double t);
    void saveResume();
    void openNow(double t);
    bool selectable(const SetRow& r) const;
    void undoCrashed(double t);
    std::wstring changeText(const Change& c) const;
    std::wstring luzIni() const { return luzDir_ + L"\\Luz.ini"; }
    void toast(const std::wstring& title, const std::wstring& sub, double t);
    int keyVk(const Manifest& m, const std::string& value) const;
    std::string keyValue(const Manifest& m, int vk) const;
    ModRow* currentMod();

    void prepare(Gfx& g, float h);
    void drop();
    IDWriteTextLayout* layout(Gfx& g, const std::wstring& s, const Font& f);
    D2D1_SIZE_F size(Gfx& g, const std::wstring& s, const Font& f);
    void text(Gfx& g, const std::wstring& s, const Font& f, float x, float y, D2D1_COLOR_F c, int align = 0);
    void textMid(Gfx& g, const std::wstring& s, const Font& f, float x, float cy, D2D1_COLOR_F c, int align = 0);
    ID2D1SolidColorBrush* solid(D2D1_COLOR_F c);
    void toggle(Gfx& g, float right, float cy, float knob, bool onLight, float s);
    // STYLE: 0 on the card, 1 on the highlight, 2 waiting for a key, 3 white (hints), 4 in conflict,
    // 5 in conflict on the highlight.
    float chip(Gfx& g, const std::wstring& label, float right, float cy, int style, float s, double t);
    void paintCard(Gfx& g, float w, float h, double t, double dt);
    void paintToast(Gfx& g, float w, double t);

    // Fixed at start.
    std::wstring dir_, host_, self_, hostName_, hostVersion_, luzDir_;
    Manifest luzManifest_;  // Luz's own settings, in Luz\Luz.ini
    std::map<std::wstring, bool> startedOn_;

    // Between threads.
    std::atomic<bool> want_{false}, capturing_{false}, pending_{false};
    std::atomic<int> openVk_{VK_F3}, profileVk_{0};
    std::mutex keysLock_;
    std::vector<std::pair<Key, int>> keys_;

    // Render thread.
    std::string lang_ = "en";
    bool live_ = true;
    std::vector<ModRow> mods_;
    std::vector<ModFile> locked_;
    std::vector<Profile> profiles_;
    std::vector<Change> safe_;
    std::vector<KeyUse> keyUses_;
    std::map<std::wstring, std::vector<std::pair<KeyUse, KeyUse>>> conflicts_;  // file -> (its key, the other's)
    int sel_ = 0;
    View view_ = View::Mods;
    std::vector<SetRow> rows_;
    const Manifest* rowsManifest_ = nullptr;
    std::wstring rowsFile_, rowsMod_;
    int setSel_ = 0;
    std::wstring status_;
    D2D1_COLOR_F statusColor_{};
    int deleteArmed_ = -1;
    bool isOpen_ = false, ended_ = false;
    std::wstring resumeMod_;
    int resumeView_ = -1, resumeRow_ = -1;
    float amount_ = 0;
    double openedAt_ = 0, last_ = 0, pageAt_ = -10;
    int pageDir_ = 1;
    float scroll_ = 0, hlY_ = -1, hlH_ = 0;
    double reloadAt_ = -1, insertDownAt_ = -1, reloadSentAt_ = -1;
    bool safeStart_ = true, resumeToast_ = false;
    std::map<std::wstring, bool> resumeStarted_;  // layer mods switched in this game, carried over a reload
    std::wstring toastTitle_, toastSub_;
    double toastAt_ = -10;

    float s_ = 0, shadowH_ = 0;
    Sign logo_, shadow_, chipGlow_[5], switchGlow_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> card_, highlight_, underline_, fadeTop_, fadeBottom_;
    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> glow_;
    std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<IDWriteTextLayout>> layouts_;
};

}  // namespace luz::ui
