// Luz's screen: a glass card on the right of the game, in the game's night blues with Luz's pink, under the neon
// "luz". Three tabs: the mods (switch one; open its settings, from its manifest), profiles (which mods are on, applied
// at once), and Luz's own settings. A change that a plugin only takes when loaded applies at once: Luz has LuzHook
// reload the plugins (Luz too, which comes back where it was). After a game that didn't close normally, Luz offers
// to undo what was changed in it.
#pragma once
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/catalog.h"
#include "core/manifest.h"
#include "core/mods.h"
#include "core/state.h"
#include "ui/cardlock.h"
#include "ui/kit.h"
#include "ui/neon.h"
#include "ui/overlay.h"

namespace luz::ui {

enum class Key { Open, Up, Down, Left, Right, Switch, Back, Capture, TabPrev, TabNext, Delete, NextProfile };

class Screen final : public Painter {
public:
    // DIR: the mods folder. HOST/SELF: the hook's file and Luz's own. HOST_VERSION: "0.6.0" or "".
    // DIR: mods\Luz, where Luz.asi is (the plugins, the manifests, settings\); the layer DLLs and HOST
    // (LuzHook.dll) are in the folder above it.
    Screen(std::wstring dir, std::wstring host, std::wstring self, std::wstring hostName, std::wstring hostVersion);

    // From the keyboard handler: any thread.
    void key(Key k, int vk = 0);
    bool open() const { return want_; }
    bool capturing() const { return capturing_; }
    int openKey() const { return openVk_; }
    int profileKey() const { return profileVk_; }
    // The process is ending normally (DllMain, DLL_PROCESS_DETACH at exit).
    void processExit();

    // Injects an offline catalog URL for testing (overrides default GitHub Pages URL).
    void setCatalogUrlOverride(std::wstring url) { catalogUrlOverride_ = std::move(url); }

    bool active() override;
    void tick(double t) override;
    void paint(Gfx& g, float w, float h, double t) override;
    void onDeviceLost() override;
    void onGameClosed() override;
    void onStop() override;

private:
    struct ModRow {
        ModFile mod;
        std::wstring name, sub, meta, desc, logo, monogram;
        bool favorite = false;
        int color = 0;
        bool startedOn = false;
        bool hasManifest = false;
        Manifest manifest;
        float knob = 0;
        std::wstring error;
        std::wstring updateVersion;  // non-empty if a newer version exists in catalog
    };
    struct SetRow {
        bool header = false;
        bool action = false;     // a row that does something (profiles, safe start, updates)
        std::wstring title, sub; // a header's or an action's text
        const Setting* item = nullptr;
        std::string value;
        float knob = 0, shown = 0;
        int index = -1;          // profiles: which profile (-1: "save the current mods"); safe start: 0 undo, 1 keep; updates: action id
    };
    enum class View { Mods, Profiles, Luz, ModSettings, Safe, History, Updates };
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
    void buildHistory();
    void buildUpdates();
    void startUpdateCheck(bool forceToast = false);
    void pollUpdateCheck(double t);
    void launchInstaller(bool autoUpdate, double t);
    const luz::UpdateItem* updateForMod(const std::wstring& fileName) const;
    void favorite(ModRow& row);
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
    void toast(const std::wstring& title, const std::wstring& sub, double t, Tone tone = Tone::Success);
    int keyVk(const Manifest& m, const std::string& value) const;
    std::string keyValue(const Manifest& m, int vk) const;
    ModRow* currentMod();

    void drop();
    void paintCard(Gfx& g, float w, float h, double t, double dt);

    // Fixed at start.
    std::wstring dir_, modsDir_, host_, self_, hostName_, hostVersion_, luzDir_;
    bool devMode_ = false;  // LuzHook's console (`) is on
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
    Tone statusTone_{};
    int deleteArmed_ = -1;
    bool isOpen_ = false, ended_ = false;
    std::wstring resumeMod_;
    int resumeView_ = -1, resumeRow_ = -1;
    float amount_ = 0;
    double openedAt_ = 0, last_ = 0, pageAt_ = -10;
    int pageDir_ = 1;
    ListMotion list_;
    double reloadAt_ = -1, reloadSentAt_ = -1;
    bool safeStart_ = true, resumeToast_ = false;
    std::map<std::wstring, bool> resumeStarted_;  // layer mods switched in this game, carried over a reload
    Notices notices_;
    std::vector<Message> history_;
    bool startup_ = true, banner_ = false, bannerWarning_ = false;
    double bannerAt_ = -1;
    std::wstring bannerInfo_, bannerKeys_;

    // Async update check state (shared with detached worker so hot-reload/unload never dangles).
    struct UpdateAsync {
        std::mutex lock;
        std::atomic<bool> done{false};
        bool ok = false;
        bool forceToast = false;
        std::string error;
        luz::InstalledState installed;
        std::vector<luz::UpdateItem> updates;
    };
    std::shared_ptr<UpdateAsync> updateJob_;
    bool updateCheckEnabled_ = true;
    bool includePrerelease_ = true;
    bool updateChecking_ = false;
    bool updateChecked_ = false;
    bool updateCheckFailed_ = false;
    bool updateNotified_ = false;
    std::wstring catalogUrlOverride_;
    luz::InstalledState installedState_;
    std::vector<luz::UpdateItem> updates_;

    Kit kit_;
    CardLock cardLock_{1};
};

}  // namespace luz::ui
