#include "menu/menu.h"

#include <windows.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <map>

#include "core/keys.h"
#include "core/manifest.h"

namespace luz::menu {
namespace {

using namespace luz::ui;

constexpr const wchar_t* kVersion = L"0.3";

// LuzMenu's words in German. Anything not here stays English.
const std::map<std::wstring, std::wstring>& german() {
    static const std::map<std::wstring, std::wstring> t = {
        {L"MENU", L"MENÜ"},
        {L"Player", L"Spieler"},
        {L"Settings", L"Einstellungen"},
        {L"Condition", L"Zustand"},
        {L"Protection", L"Schutz"},
        {L"Movement", L"Bewegung"},
        {L"Being noticed", L"Auffallen"},
        {L"Money", L"Geld"},
        {L"General", L"Allgemein"},
        {L"Keys", L"Tasten"},
        {L"Health", L"Gesundheit"},
        {L"Stamina", L"Ausdauer"},
        {L"Live from the game. 5 pins it full: run, swim and climb without tiring.",
         L"Live aus dem Spiel. 5 heftet sie voll an: Rennen, Schwimmen und Klettern ohne Erschöpfung."},
        {L"Vitals", L"Vitalwerte"},
        {L"not active", L"nicht aktiv"},
        {L"The game keeps no vitals for you now", L"Das Spiel führt gerade keine Vitalwerte für dich"},
        {L"The six values the game keeps for you besides your health, each live and each pinnable.",
         L"Die sechs Werte, die das Spiel neben der Gesundheit für dich führt, jeder live und jeder anheftbar."},
        {L"Vital 1", L"Wert 1"},
        {L"Vital 2", L"Wert 2"},
        {L"Vital 3", L"Wert 3"},
        {L"Vital 4", L"Wert 4"},
        {L"Vital 5", L"Wert 5"},
        {L"Vital 6", L"Wert 6"},
        {L"Fill up", L"Alles auffüllen"},
        {L"Your health, live from the game. 5 pins it: the game can't change it any more.",
         L"Deine Gesundheit, live aus dem Spiel. 5 heftet sie an: Das Spiel kann sie nicht mehr ändern."},
        {L"One of the six vitals, live from the game; which is which is still being found out.",
         L"Einer der sechs Vitalwerte, live aus dem Spiel; welcher was ist, wird noch erforscht."},
        {L"How fast you walk and run: half to five times the game's speed. 5 switches between the game's and yours, digits type it.",
         L"Wie schnell du gehst und rennst: halb bis fünfmal so schnell wie im Spiel. 5 wechselt zwischen Spiel und deinem Wert, Ziffern tippen ihn."},
        {L"Maximum health", L"Höchstgesundheit"},
        {L"How much health you can have, from half to five times the game's.",
         L"Wie viel Gesundheit du haben kannst, von halb bis fünfmal so viel wie im Spiel."},
        {L"Healing by itself", L"Selbstheilung"},
        {L"How fast health comes back on its own: x0 never, x1 as in the game, up to x20.",
         L"Wie schnell die Gesundheit von selbst zurückkommt: x0 nie, x1 wie im Spiel, bis x20."},
        {L"Stamina use", L"Ausdauer-Verbrauch"},
        {L"How fast running, swimming and climbing tire you: 0 % never, 100 % as in the game.",
         L"Wie schnell dich Rennen, Schwimmen und Klettern ermüden: 0 % nie, 100 % wie im Spiel."},
        {L"Clean up", L"Sauber machen"},
        {L"Blood, dirt and wetness off you.", L"Blut, Schmutz und Nässe weg."},
        {L"Cleaned up", L"Sauber"},
        {L"Gliding", L"Gleiten"},
        {L"Falls slow down: at 100 % you sink like a feather and land softly, from any height.",
         L"Stürze werden langsamer: bei 100 % sinkst du wie eine Feder und landest sanft, aus jeder Höhe."},
        {L"Swimming speed", L"Schwimmtempo"},
        {L"How fast you swim, on the water and under it: up to five times the game's speed.",
         L"Wie schnell du schwimmst, an der Oberfläche und darunter: bis fünfmal so schnell wie im Spiel."},
        {L"How fast you are wanted", L"Wie schnell gesucht"},
        {L"How quickly the police notice what you do: 0 % hardly at all, 100 % as in the game.",
         L"Wie schnell die Polizei bemerkt, was du tust: 0 % kaum, 100 % wie im Spiel."},
        {L"How high you jump: x1 is the game's own jump, x10 about ten times as high.",
         L"Wie hoch du springst: x1 ist der Sprung des Spiels, x10 etwa zehnmal so hoch."},
        {L"Live from the game. 5 pins it: at no star you are never wanted, at three the chase never ends.",
         L"Live aus dem Spiel. 5 heftet sie an: bei keinem Stern wirst du nie gesucht, bei drei endet die Jagd nie."},
        {L"The most stars the police can give you; five is the game's own.",
         L"Die meisten Sterne, die dir die Polizei geben kann; fünf ist der Wert des Spiels."},
        {L"Who doesn't react to you: the police, even while you are wanted, or everyone.",
         L"Wer nicht auf dich reagiert: die Polizei, auch wenn du gesucht wirst, oder alle."},
        {L"Health, stamina and the six vitals full. The preview shows your health now and after.",
         L"Gesundheit, Ausdauer und die sechs Vitalwerte voll. Die Vorschau zeigt die Gesundheit jetzt und danach."},
        {L"Invincible", L"Unverwundbar"},
        {L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again.",
         L"Kein Schaden durch Schüsse, Stürze, Explosionen oder Feuer. Aus: wieder normal verwundbar."},
        {L"Falling over", L"Umfallen"},
        {L"Whether hits and shoves knock you over.", L"Ob Treffer und Stöße dich umwerfen."},
        {L"As in the game", L"Wie im Spiel"},
        {L"Never", L"Nie"},
        {L"Running speed", L"Lauftempo"},
        {L"Jump height", L"Sprunghöhe"},
        {L"With Invincible off, a high landing can hurt", L"Ohne Unverwundbar kann eine hohe Landung wehtun"},
        {L"Wanted level", L"Fahndung"},
        {L"Highest wanted level", L"Höchste Fahndung"},
        {L"Who ignores you", L"Wer dich ignoriert"},
        {L"Nobody", L"Niemand"},
        {L"The police", L"Die Polizei"},
        {L"Everyone", L"Alle"},
        {L"Visibility", L"Sichtbarkeit"},
        {L"How much of you is seen: 100 % as in the game, 0 % invisible, see-through in between.",
         L"Wie viel von dir zu sehen ist: 100 % wie im Spiel, 0 % unsichtbar, dazwischen durchscheinend."},
        {L"Cash", L"Bargeld"},
        {L"What you carry now.", L"Was du gerade bei dir hast."},
        {L"+$250,000", L"+250.000 $"},
        {L"The game's own cash cheat. The preview shows your cash now and after.",
         L"Der Geld-Cheat des Spiels. Die Vorschau zeigt dein Bargeld jetzt und danach."},
        {L"Counts in your story save", L"Zählt in deinem Story-Spielstand"},
        {L"Reset this tab", L"Diesen Tab zurücksetzen"},
        {L"Everything on this tab back to the game's own values, and nothing pinned.",
         L"Alles in diesem Tab zurück auf die Werte des Spiels, nichts mehr angeheftet."},
        {L"Language", L"Sprache"},
        {L"The language of LuzMenu. Automatic follows Windows.", L"Die Sprache von LuzMenu. Automatisch folgt Windows."},
        {L"Automatic", L"Automatisch"},
        {L"Restore at start", L"Beim Start wiederherstellen"},
        {L"Values you changed and values you pinned are set again at the next start.",
         L"Geänderte und angeheftete Werte gelten beim nächsten Start wieder."},
        {L"Open LuzMenu", L"LuzMenu öffnen"},
        {L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.",
         L"Öffnet und schließt LuzMenu. Luz warnt, wenn eine andere Mod dieselbe Taste nutzt."},
        {L"On", L"An"},
        {L"Off", L"Aus"},
        {L"Game", L"Spiel"},
        {L"NONE", L"KEINE"},
        {L"PRESS A KEY", L"TASTE DRÜCKEN"},
        {L"Press the key to use. Esc keeps the one it has.", L"Drück die neue Taste. Esc behält die alte."},
        {L"Type the value, 5 or Enter takes it, Esc drops it.", L"Tipp den Wert, 5 oder Enter übernimmt, Esc verwirft."},
        {L"Not a number", L"Keine Zahl"},
        {L"Action", L"Aktion"},
        {L"Live from the game", L"Live aus dem Spiel"},
        {L"Pinned: the game can't change it", L"Angeheftet: Das Spiel kann den Wert nicht ändern"},
        {L"Pinned", L"Angeheftet"},
        {L"Unpinned", L"Gelöst"},
        {L"Only pinning works here: 5", L"Hier geht nur Anheften: 5"},
        {L"The game gives no stamina to read; 5 still pins it full",
         L"Das Spiel gibt die Ausdauer nicht zu lesen; 5 heftet sie trotzdem voll an"},
        {L"The game gives no value to read here", L"Das Spiel gibt hier keinen Wert zu lesen"},
        {L"Waits until you are in the game", L"Wartet, bis du im Spiel bist"},
        {L"This LuzHook gives LuzMenu no natives", L"Dieser LuzHook gibt LuzMenu keine Natives"},
        {L"NO NATIVES", L"KEINE NATIVES"},
        {L"WAITING FOR THE GAME", L"WARTET AUF DAS SPIEL"},
        {L"Healed", L"Geheilt"},
        {L"Cash added", L"Bargeld hinzugefügt"},
        {L"The cash cheat ran, the cash did not change", L"Der Geld-Cheat lief, das Bargeld blieb gleich"},
        {L"The cash cheat did not run (LuzHook.log says why)", L"Der Geld-Cheat lief nicht (LuzHook.log sagt warum)"},
        {L"This LuzHook has no cash cheat", L"Dieser LuzHook hat keinen Geld-Cheat"},
        {L"The other character is not available", L"Der andere Charakter ist nicht da"},
        {L"Brought the other character", L"Anderen Charakter hergeholt"},
        {L"Everything on this tab is back to the game's", L"Alles in diesem Tab ist wieder wie im Spiel"},
        {L"Applied", L"Übernommen"},
        {L"Could not write LuzMenu.ini", L"LuzMenu.ini ließ sich nicht schreiben"},
        {L"SWITCH", L"SCHALTEN"},
        {L"CHANGE", L"ÄNDERN"},
        {L"GAME", L"SPIEL"},
        {L"PIN", L"ANHEFTEN"},
        {L"UNPIN", L"LÖSEN"},
        {L"TAKE", L"ÜBERNEHMEN"},
        {L"DROP", L"VERWERFEN"},
        {L"OPEN", L"ÖFFNEN"},
        {L"BACK", L"ZURÜCK"},
        {L"DO", L"AUSFÜHREN"},
        {L"CLOSE", L"SCHLIESSEN"},
        {L"KEEP", L"BEHALTEN"},
        {L"TABS", L"TABS"},
    };
    return t;
}

const char* kLangValues[] = {"auto", "en", "de"};

// What 5 switches a slider to from the game's value, before it has had one of its own.
constexpr int kFirstOwn[kFeatureCount] = {1, 1, 1, 0, 200, 50, 2, 200, 50, 0, 60, 20, 50};

// How long a value set from the card is shown before the game's own is again.
constexpr double kEditShown = 1.5;

}  // namespace

// ---- Start ------------------------------------------------------------------------------------------------------

MenuScreen::MenuScreen(std::wstring dir, std::wstring hostName, std::wstring hostVersion, Shared* shared)
    : dir_(std::move(dir)), hostName_(std::move(hostName)), hostVersion_(std::move(hostVersion)), shared_(shared) {
    CreateDirectoryW((dir_ + L"\\settings").c_str(), nullptr);
    ini_ = dir_ + L"\\settings\\LuzMenu.ini";
    for (double& a : editedAt_) a = -10;
    buildTabs();
    loadIni(true);
    noteOwnWrite();
    snap_ = shared_->snapshot();
}

void MenuScreen::buildTabs() {
    auto header = [](const wchar_t* label) {
        Row r;
        r.kind = Kind::Header;
        r.label = label;
        return r;
    };
    auto row = [](Kind k, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r;
        r.kind = k;
        r.label = label;
        r.help = help;
        r.note = note;
        return r;
    };
    auto feature = [&](Kind k, int f, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r = row(k, label, help, note);
        r.feature = f;
        return r;
    };
    auto live = [&](Kind k, int l, const wchar_t* label, const wchar_t* help) {
        Row r = row(k, label, help);
        r.live = l;
        return r;
    };
    auto action = [&](Act a, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r = row(Kind::Action, label, help, note);
        r.act = a;
        return r;
    };

    // The vitals' page.
    Tab vitals{L"Vitals", L'\xE95E', {}};
    {
        static const wchar_t* names[6] = {L"Vital 1", L"Vital 2", L"Vital 3", L"Vital 4", L"Vital 5", L"Vital 6"};
        for (int i = 0; i < 6; i++)
            vitals.rows.push_back(live(Kind::Live, kVital0 + i, names[i],
                                       L"One of the six vitals, live from the game; which is which is still being found out."));
    }
    pages_ = {vitals};

    Tab player{L"Player", L'\xE77B', {}};
    auto& p = player.rows;
    p.push_back(header(L"Condition"));
    p.push_back(live(Kind::Live, kHealth, L"Health",
                     L"Your health, live from the game. 5 pins it: the game can't change it any more."));
    p.push_back(feature(Kind::Slider, kMaxHealth, L"Maximum health",
                        L"How much health you can have, from half to five times the game's."));
    p.push_back(feature(Kind::Slider, kRegen, L"Healing by itself",
                        L"How fast health comes back on its own: x0 never, x1 as in the game, up to x20."));
    {
        Row r = live(Kind::Live, kStamina, L"Stamina",
                     L"Live from the game. 5 pins it full: run, swim and climb without tiring.");
        r.settable = false;
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kStaminaUse, L"Stamina use",
                        L"How fast running, swimming and climbing tire you: 0 % never, 100 % as in the game."));
    {
        Row r = row(Kind::Page, L"Vitals",
                    L"The six values the game keeps for you besides your health, each live and each pinnable.");
        r.page = 0;
        p.push_back(r);
    }
    p.push_back(action(Act::Heal, L"Fill up", L"Health, stamina and the six vitals full. The preview shows your health now and after."));
    p.push_back(action(Act::Clean, L"Clean up", L"Blood, dirt and wetness off you."));
    p.push_back(header(L"Protection"));
    p.push_back(feature(Kind::Toggle, kGod, L"Invincible",
                        L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again."));
    {
        Row r = feature(Kind::Choice, kRagdoll, L"Falling over", L"Whether hits and shoves knock you over.");
        r.options = {L"As in the game", L"Never"};
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kGlide, L"Gliding",
                        L"Falls slow down: at 100 % you sink like a feather and land softly, from any height."));
    p.push_back(header(L"Movement"));
    p.push_back(feature(Kind::Slider, kRunRate, L"Running speed",
                        L"How fast you walk and run: half to five times the game's speed. 5 switches between the game's and yours, digits type it."));
    p.push_back(feature(Kind::Slider, kSwim, L"Swimming speed",
                        L"How fast you swim, on the water and under it: up to five times the game's speed."));
    p.push_back(feature(Kind::Slider, kJump, L"Jump height",
                        L"How high you jump: x1 is the game's own jump, x10 about ten times as high.",
                        L"With Invincible off, a high landing can hurt"));
    p.push_back(header(L"Being noticed"));
    p.push_back(live(Kind::Stars, kWanted, L"Wanted level",
                     L"Live from the game. 5 pins it: at no star you are never wanted, at three the chase never ends."));
    p.push_back(feature(Kind::Stars, kMaxWanted, L"Highest wanted level",
                        L"The most stars the police can give you; five is the game's own."));
    p.push_back(feature(Kind::Slider, kWantedRate, L"How fast you are wanted",
                        L"How quickly the police notice what you do: 0 % hardly at all, 100 % as in the game."));
    {
        Row r = feature(Kind::Choice, kIgnore, L"Who ignores you",
                        L"Who doesn't react to you: the police, even while you are wanted, or everyone.");
        r.options = {L"Nobody", L"The police", L"Everyone"};
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kVisibility, L"Visibility",
                        L"How much of you is seen: 100 % as in the game, 0 % invisible, see-through in between."));
    p.push_back(header(L"Money"));
    p.push_back(row(Kind::Value, L"Cash", L"What you carry now."));
    p.push_back(action(Act::AddCash, L"+$250,000", L"The game's own cash cheat. The preview shows your cash now and after.",
                       L"Counts in your story save"));
    p.push_back(row(Kind::Reset, L"Reset this tab", L"Everything on this tab back to the game's own values, and nothing pinned."));

    Tab settings{L"Settings", L'\xE713', {}};
    auto& s = settings.rows;
    s.push_back(header(L"General"));
    {
        Row r = row(Kind::Choice, L"Language", L"The language of LuzMenu. Automatic follows Windows.");
        r.setting = "luzmenu.language";
        r.options = {L"Automatic", L"English", L"Deutsch"};
        s.push_back(r);
    }
    {
        Row r = row(Kind::Toggle, L"Restore at start",
                    L"Values you changed and values you pinned are set again at the next start.");
        r.setting = "luzmenu.restore";
        s.push_back(r);
    }
    s.push_back(header(L"Keys"));
    {
        Row r = row(Kind::KeyBind, L"Open LuzMenu", L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.");
        r.setting = "keys.open";
        s.push_back(r);
    }
    tabs_ = {player, settings};
}

void MenuScreen::loadIni(bool atStart) {
    std::string l = iniGet(ini_, "luzmenu.language", "auto");
    if (l != "en" && l != "de") l = "auto";
    langSetting_ = l;
    lang_ = l == "auto" ? (PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN ? "de" : "en") : l;
    restore_ = iniGet(ini_, "luzmenu.restore", "1") != "0";
    int open = vkFromName(iniGet(ini_, "keys.open", "F2"));
    openVk_ = open ? open : VK_F2;
    const bool fresh = atStart && !restore_;
    for (int f = 0; f < kFeatureCount; f++) {
        const Range& r = kFeatureRange[f];
        shared_->want[f] = fresh ? r.game : iniValue(iniGet(ini_, std::string("player.") + kFeatureKeys[f]), r, r.game);
    }
    for (int i = 0; i < kLiveCount; i++) {
        Range r = kLiveRange[i];
        if (i == kHealth) r.hi = INT_MAX;  // its top is known only in game
        shared_->pinned[i] = fresh ? kUnpinned : iniValue(iniGet(ini_, std::string("pin.") + kLiveKeys[i]), r, kUnpinned);
    }
}

// The file's last write time, to tell another program's change from LuzMenu's own.
static ULONGLONG writeTime(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return 0;
    return (static_cast<ULONGLONG>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
}

void MenuScreen::noteOwnWrite() { iniTime_ = writeTime(ini_); }

// LuzMenu.ini changed by something else (Luz, by hand): read it again. Twice a second.
void MenuScreen::watchIni(double t) {
    if (t < nextWatch_) return;
    nextWatch_ = t + 0.5;
    ULONGLONG now = writeTime(ini_);
    if (now == iniTime_) return;
    iniTime_ = now;
    loadIni(false);
}

std::wstring MenuScreen::tr(const std::wstring& en) const {
    if (lang_ != "de") return en;
    const auto& t = german();
    auto it = t.find(en);
    return it == t.end() ? en : it->second;
}

// ---- Values -----------------------------------------------------------------------------------------------------

void MenuScreen::writeIni(const std::string& key, const std::string& v) {
    if (!iniSet(ini_, key, v)) {
        status_ = tr(L"Could not write LuzMenu.ini");
        statusColor_ = red();
    }
    noteOwnWrite();
}

void MenuScreen::setFeature(int f, int v) {
    v = clampTo(kFeatureRange[f], v);
    shared_->want[f] = v;
    writeIni(std::string("player.") + kFeatureKeys[f], iniText(v, kFeatureRange[f].unit));
}

void MenuScreen::pin(int l, int v) {
    shared_->pinned[l] = v;
    writeIni(std::string("pin.") + kLiveKeys[l], v == kUnpinned ? "" : iniText(v, kLiveRange[l].unit));
}

// A live value set from the card: held there if it is pinned, else set once.
void MenuScreen::setLive(int l, int v, double t) {
    edited_[l] = v;
    editedAt_[l] = t;
    if (shared_->pinned[l] != kUnpinned) pin(l, v);
    else shared_->post({Act::SetLive, l, v});
}

void MenuScreen::setSetting(const Row& r, const std::string& v) {
    if (!iniSet(ini_, r.setting, v)) {
        status_ = tr(L"Could not write LuzMenu.ini");
        statusColor_ = red();
        return;
    }
    noteOwnWrite();
    loadIni(false);
    status_ = tr(L"Applied");
    statusColor_ = green();
}

Range MenuScreen::rangeOf(const Row& r) const {
    if (r.feature >= 0) return kFeatureRange[r.feature];
    if (r.live >= 0) return liveRange(snap_, r.live);
    return {0, static_cast<int>(r.options.size()) - 1, 1, 0, Unit::Count};
}

// The row's value now; a live one as the card last set it, pinned it, or the game shows it (-1: not known).
int MenuScreen::rowValue(const Row& r, double t) const {
    if (r.feature >= 0) return shared_->want[r.feature];
    if (r.live >= 0) {
        if (t - editedAt_[r.live] < kEditShown) return edited_[r.live];
        const int p = shared_->pinned[r.live];
        return p != kUnpinned ? p : liveValue(snap_, r.live);
    }
    if (r.setting == "luzmenu.restore") return restore_ ? 1 : 0;
    if (r.setting == "luzmenu.language") {
        for (int i = 0; i < 3; i++)
            if (langSetting_ == kLangValues[i]) return i;
    }
    return 0;
}

bool MenuScreen::rowActive(const Row& r) const {
    if (r.feature >= 0) return shared_->want[r.feature] != kFeatureRange[r.feature].game;
    if (r.live >= 0) return shared_->pinned[r.live] != kUnpinned;
    if (r.kind == Kind::Page) {
        for (const Row& x : pages_[r.page].rows)
            if (rowActive(x)) return true;
    }
    return false;
}

bool MenuScreen::vitalsKnown() const {
    for (int i = 0; i < 6; i++)
        if (liveValue(snap_, kVital0 + i) >= 0) return true;
    return false;
}

std::wstring MenuScreen::valueText(const Row& r, int v) const {
    if (v < 0) return L"–";
    const bool de = lang_ == "de";
    if (r.live == kHealth) return std::to_wstring(v) + L" / " + std::to_wstring(rangeOf(r).hi);
    return formatValue(v, rangeOf(r).unit, de);
}

// ---- Input ------------------------------------------------------------------------------------------------------

void MenuScreen::key(Key k, int vk) {
    if (k == Key::Open) {
        if (capturing_) return;
        want_ = !want_;
    } else {
        if (!want_) return;
        std::lock_guard<std::mutex> lock(keysLock_);
        keys_.emplace_back(k, vk);
        pending_ = true;
    }
    wake();
}

std::vector<MenuScreen::Row>& MenuScreen::rows() { return page_ >= 0 ? pages_[page_].rows : tabs_[tab_].rows; }

bool MenuScreen::selectable(const Row& r) const { return r.kind != Kind::Header; }

void MenuScreen::moveSel(int dir) {
    status_.clear();
    auto& rs = rows();
    const int n = static_cast<int>(rs.size());
    for (int i = 1; i <= n; i++) {
        int j = ((sel_ + dir * i) % n + n) % n;
        if (selectable(rs[j])) {
            sel_ = j;
            return;
        }
    }
}

void MenuScreen::say(const std::wstring& text, D2D1_COLOR_F color, double t) {
    status_ = text;
    statusColor_ = color;
    statusAt_ = t;
}

bool MenuScreen::typeable(const Row& r) const {
    return r.kind == Kind::Slider || r.kind == Kind::Stars || (r.kind == Kind::Live && r.settable);
}

// 4 and 6.
void MenuScreen::change(Row& r, int dir, double t) {
    switch (r.kind) {
    case Kind::Toggle: {
        const int now = rowValue(r, t), v = dir > 0 ? 1 : 0;
        if (v == now) return;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setSetting(r, v ? "1" : "0");
        break;
    }
    case Kind::Choice: {
        const int n = static_cast<int>(r.options.size());
        const int v = ((rowValue(r, t) + dir) % n + n) % n;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setSetting(r, kLangValues[v]);
        break;
    }
    case Kind::Slider:
    case Kind::Stars:
    case Kind::Live: {
        if (r.kind == Kind::Live && !r.settable) {
            say(tr(L"Only pinning works here: 5"), white(0.7f), t);
            return;
        }
        const int now = rowValue(r, t);
        if (now < 0) {
            say(tr(L"The game gives no value to read here"), amber(), t);
            return;
        }
        const int v = nudge(rangeOf(r), now, dir, nudges_);
        if (v == now) return;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setLive(r.live, v, t);
        break;
    }
    default: break;
    }
}

// 5 and Enter.
void MenuScreen::select(Row& r, double t) {
    switch (r.kind) {
    case Kind::Toggle:
    case Kind::Choice: {
        if (r.kind == Kind::Toggle) change(r, rowValue(r, t) ? -1 : 1, t);
        else change(r, 1, t);
        break;
    }
    case Kind::Slider:
    case Kind::Stars:
        if (r.feature >= 0) {  // between the game's value and your own
            const int now = shared_->want[r.feature], game = kFeatureRange[r.feature].game;
            if (now != game) {
                r.last = now;
                setFeature(r.feature, game);
            } else {
                setFeature(r.feature, r.last >= 0 ? r.last : kFirstOwn[r.feature]);
            }
            break;
        }
        [[fallthrough]];
    case Kind::Live: {
        if (shared_->pinned[r.live] != kUnpinned) {
            pin(r.live, kUnpinned);
            say(tr(L"Unpinned"), white(0.7f), t);
            break;
        }
        int v = r.settable ? rowValue(r, t) : kLiveRange[r.live].hi;
        if (v < 0) v = kLiveRange[r.live].game;  // not readable: pinned at the game's full value
        if (r.live == kHealth && v < 1) {
            say(tr(L"The game gives no value to read here"), amber(), t);
            break;
        }
        pin(r.live, v);
        say(tr(L"Pinned") + L"  ·  " + valueText(r, v), rgba(kPink), t);
        break;
    }
    case Kind::Action:
        if (r.act == Act::AddCash) cashBefore_ = snap_.cash, cashAfter_ = -1;
        shared_->post({r.act});
        break;
    case Kind::Reset:
        for (int f = 0; f < kFeatureCount; f++)
            if (shared_->want[f] != kFeatureRange[f].game) setFeature(f, kFeatureRange[f].game);
        for (int l = 0; l < kLiveCount; l++)
            if (shared_->pinned[l] != kUnpinned) pin(l, kUnpinned);
        say(tr(L"Everything on this tab is back to the game's"), green(), t);
        break;
    case Kind::KeyBind: capturing_ = true; break;
    case Kind::Page:
        if (r.page == 0 && !vitalsKnown()) {
            say(tr(L"The game keeps no vitals for you now"), amber(), t);
            break;
        }
        pageSel_ = sel_;
        page_ = r.page;
        sel_ = -1;
        moveSel(1);
        pageAt_ = t;
        pageDir_ = 1;
        list_.reset();
        break;
    default: break;
    }
}

// Del: the game's own value back.
void MenuScreen::toDefault(Row& r, double t) {
    if (r.feature >= 0) {
        const int now = shared_->want[r.feature], game = kFeatureRange[r.feature].game;
        if (now == game) return;
        if (r.kind == Kind::Slider || r.kind == Kind::Stars) r.last = now;
        setFeature(r.feature, game);
    } else if (r.live >= 0 && shared_->pinned[r.live] != kUnpinned) {
        pin(r.live, kUnpinned);
        say(tr(L"Unpinned"), white(0.7f), t);
    }
}

void MenuScreen::commitTyped(Row& r, double t) {
    typing_ = false;
    int v = 0;
    if (!parseTyped(typed_, rangeOf(r), v)) {
        say(tr(L"Not a number"), red(), t);
        return;
    }
    if (r.feature >= 0) setFeature(r.feature, v);
    else if (r.live >= 0) setLive(r.live, v, t);
}

void MenuScreen::onKey(Key k, int vk, double t) {
    if (!isOpen_) return;
    auto& rs = rows();
    if (sel_ < 0 || sel_ >= static_cast<int>(rs.size())) return;
    Row& r = rs[sel_];

    // Typing a value: digits, one back, take it, or drop it. Anything else drops it too, then does what it does.
    if (k == Key::Char) {
        if (!typing_) {
            if (!typeable(r)) return;
            typing_ = true;
            typed_.clear();
        }
        if (typed_.size() < 8) typed_ += static_cast<wchar_t>(vk);
        return;
    }
    if (typing_) {
        if (k == Key::Erase) {
            if (!typed_.empty()) typed_.pop_back();
            if (typed_.empty()) typing_ = false;
            return;
        }
        if (k == Key::Select) return commitTyped(r, t);
        typing_ = false;
        if (k == Key::Cancel || k == Key::Back) return;
    }
    if (k == Key::Erase || k == Key::Cancel) k = Key::Back;

    if ((k == Key::TabPrev || k == Key::TabNext) && !capturing_) {
        const int n = static_cast<int>(tabs_.size());
        tab_ = (tab_ + (k == Key::TabNext ? 1 : n - 1)) % n;
        page_ = -1;
        pageAt_ = t;
        pageDir_ = k == Key::TabNext ? 1 : -1;
        list_.reset();
        status_.clear();
        sel_ = 0;
        moveSel(1);
        return;
    }
    if (k == Key::Capture) {
        capturing_ = false;
        if (vk == VK_ESCAPE || vk == VK_BACK || vk == VK_GAMEPAD_B || vk == 0) return;
        setSetting(r, vkName(vk));
        return;
    }
    // Held 4 or 6 on the same row: bigger steps (the first repeat comes after the keyboard's delay).
    if (k == Key::Left || k == Key::Right) {
        if (k == lastNudge_ && sel_ == nudgeRow_ && t - nudgeAt_ < 0.6) nudges_++;
        else nudges_ = 0;
        lastNudge_ = k;
        nudgeRow_ = sel_;
        nudgeAt_ = t;
    }
    switch (k) {
    case Key::Up: moveSel(-1); return;
    case Key::Down: moveSel(1); return;
    case Key::Back:
        if (page_ >= 0) {
            page_ = -1;
            sel_ = pageSel_;
            pageAt_ = t;
            pageDir_ = -1;
            list_.reset();
            status_.clear();
        } else {
            want_ = false;
        }
        return;
    case Key::Left: change(r, -1, t); return;
    case Key::Right: change(r, 1, t); return;
    case Key::Default: toDefault(r, t); return;
    case Key::Select: select(r, t); return;
    default: return;
    }
}

bool MenuScreen::active() { return want_ || amount_ > 0 || last_ < toastAt_ + 3.2; }

void MenuScreen::tick(double t) {
    if (want_ && !isOpen_) {
        isOpen_ = true;
        openedAt_ = t;
        pageAt_ = -10;
        list_.reset();
        status_.clear();
        capturing_ = false;
        typing_ = false;
        auto& rs = rows();
        if (sel_ < 0 || sel_ >= static_cast<int>(rs.size()) || !selectable(rs[sel_])) moveSel(1);
        cardLock_.claim();  // Luz closes
    } else if (!want_ && isOpen_) {
        isOpen_ = false;
        capturing_ = false;
        typing_ = false;
    } else if (isOpen_ && cardLock_.lost()) {
        want_ = false;  // Luz opened: one card at a time
    }
    watchIni(t);
    snap_ = shared_->snapshot();
    for (Result& r : shared_->takeResults()) {
        std::wstring text = tr(wide(r.what));
        if (r.after != r.before) {
            cashBefore_ = r.before;
            cashAfter_ = r.after;
            text += L"  ·  " + dollars(r.before, lang_ == "de") + L"  →  " + dollars(r.after, lang_ == "de");
        }
        if (want_) {
            say(text, r.ok ? green() : red(), t);
        } else {
            toastTitle_ = L"LUZMENU";
            toastSub_ = text;
            toastAt_ = t;
        }
    }
    if (pending_) {
        pending_ = false;
        std::vector<std::pair<Key, int>> keys;
        {
            std::lock_guard<std::mutex> lock(keysLock_);
            keys.swap(keys_);
        }
        for (auto& [k, vk] : keys) onKey(k, vk, t);
    }
    // A held key repeats.
    const int held = held_;
    if (held != heldSeen_) {
        heldSeen_ = held;
        heldAt_ = t;
        nextRepeat_ = t + 0.35;
    } else if (held != static_cast<int>(Key::Open) && isOpen_ && !capturing_ && t >= nextRepeat_) {
        nextRepeat_ = std::max(nextRepeat_ + 0.045, t - 0.1);
        onKey(static_cast<Key>(held), 0, t);
    }
}

// ---- Paint ------------------------------------------------------------------------------------------------------

void MenuScreen::paint(Gfx& g, float w, float h, double t) {
    const double dt = std::min(0.1, std::max(0.0, t - last_));
    last_ = t;
    amount_ = clamp01(amount_ + (want_ ? dt / 0.28 : -dt / 0.2));
    kit_.prepare(g, h);
    if (amount_ > 0) paintCard(g, w, h, t, dt);
    kit_.toast(g, w, t - toastAt_, toastTitle_, toastSub_, amount_);
}

void MenuScreen::bar(Gfx& g, float x, float cy, float w, float h, float v, D2D1_COLOR_F fill, D2D1_COLOR_F track) {
    g.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, cy - h / 2, x + w, cy + h / 2), h / 2, h / 2),
                               kit_.solid(track));
    if (v > 0.003f)
        g.dc->FillRoundedRectangle(
            D2D1::RoundedRect(D2D1::RectF(x, cy - h / 2, x + std::max(h, w * clamp01(v)), cy + h / 2), h / 2, h / 2),
            kit_.solid(fill));
}

// Five stars ending at RIGHT, LIT of them lit; MARK: a fine tick after that many (the game's own), -1 none.
void MenuScreen::stars(Gfx& g, float right, float cy, int lit, float size, float alpha, bool onLight, int mark) {
    const Font f = font(kIcons, size);
    const float step = size * 1.18f;
    for (int i = 0; i < 5; i++) {
        const float x = right - (5 - i) * step + (step - size) / 2;
        const bool on = i < lit;
        D2D1_COLOR_F c = on ? rgba(kPink, alpha) : onLight ? ink(0.22f * alpha) : white(0.22f * alpha);
        kit_.textMid(g, on ? L"\xE735" : L"\xE734", f, x, cy, c);
    }
    if (mark >= 0 && mark < 5) {
        const float x = right - (5 - mark) * step - step * 0.05f, s = kit_.scale();
        g.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x - 1.25f * s, cy - 13 * s, x + 1.25f * s, cy + 13 * s),
                                                     1.25f * s, 1.25f * s),
                                   kit_.solid(onLight ? ink(0.45f) : white(0.55f)));
    }
}

// The pin of a pinned value, its right end at RIGHT.
void MenuScreen::pinMark(Gfx& g, float right, float cy, bool hl) {
    const float s = kit_.scale();
    kit_.textMid(g, L"\xE840", font(kIcons, 22 * s), right, cy, hl ? rgba(kPink) : rgba(255, 120, 190, 1), 2);
}

void MenuScreen::paintStatus(Gfx& g, const Card& c) {
    const float s = c.s, cy = c.y + 84 * s;
    const Font smallF = font(L"Bahnschrift", 21 * s, DWRITE_FONT_WEIGHT_SEMI_LIGHT, DWRITE_FONT_STRETCH_NORMAL, 3 * s);
    if (!snap_.hasNatives || !snap_.inWorld) {
        kit_.textMid(g, tr(snap_.hasNatives ? L"WAITING FOR THE GAME" : L"NO NATIVES"), smallF, c.x1, cy, white(0.55f), 2);
        return;
    }
    float x = c.x1;
    const Font cashF = font(L"Bahnschrift", 23 * s, DWRITE_FONT_WEIGHT_SEMI_LIGHT, DWRITE_FONT_STRETCH_NORMAL, 0.5f * s);
    const std::wstring cash = snap_.cashKnown ? dollars(snap_.cash, lang_ == "de") : L"";
    kit_.textMid(g, cash, cashF, x, cy, white(0.85f), 2);
    x -= kit_.size(g, cash, cashF).width + 22 * s;
    stars(g, x, cy, snap_.wanted, 17 * s, 1, false);
    x -= 5 * 17 * s * 1.18f + 22 * s;
    const float hw = 74 * s;
    bar(g, x - hw, cy, hw, 7 * s, snap_.healthMax > 0 ? snap_.health / snap_.healthMax : 0, rgba(kPink), white(0.16f));
    x -= hw + 16 * s;
    const wchar_t* who = snap_.character == 1 ? L"JASON" : snap_.character == 2 ? L"LUCIA" : L"";
    kit_.textMid(g, who, smallF, x, cy, white(0.55f), 2);
}

void MenuScreen::paintTabs(Gfx& g, const Card& c, double t) {
    const float s = c.s, cy = c.y + kTitleY * s;
    const Font nameF = heading(34, s), iconF = font(kIcons, 26 * s);
    struct Pos {
        float x, w, iconW;
    };
    std::vector<Pos> pos;
    float x = 0;
    for (const Tab& tb : tabs_) {
        const std::wstring icon(1, tb.icon);
        const float iw = kit_.size(g, icon, iconF).width;
        const float w = iw + 12 * s + kit_.size(g, upper(tr(tb.name)), nameF).width;
        pos.push_back({x, w, iw});
        x += w + 34 * s;
    }
    // The chips 7 and 9 at the right; the tabs scroll so the active one stays in the room left of them.
    const float cw = kit_.chip(g, L"9", c.x1, cy, kChipCard, t);
    const float chipsW = cw + 8 * s + kit_.chip(g, L"7", c.x1 - cw - 8 * s, cy, kChipCard, t) + 24 * s;
    const float room = c.x1 - c.x0 - chipsW;
    const Pos& a = pos[tab_];
    float want = std::clamp(tabScroll_, a.x + a.w - room, a.x);
    want = std::max(0.f, want);
    tabScroll_ = want;  // set at once: the page slides in as it is
    g.dc->PushAxisAlignedClip(D2D1::RectF(c.x0 - 2 * s, cy - 34 * s, c.x0 + room, cy + 34 * s), D2D1_ANTIALIAS_MODE_ALIASED);
    for (size_t i = 0; i < tabs_.size(); i++) {
        const float tx = c.x0 + pos[i].x - tabScroll_;
        const bool on = static_cast<int>(i) == tab_;
        const D2D1_COLOR_F col = on ? white() : white(0.32f);
        kit_.textMid(g, std::wstring(1, tabs_[i].icon), iconF, tx, cy, on ? rgba(kPink) : col);
        kit_.textMid(g, upper(tr(tabs_[i].name)), nameF, tx + pos[i].iconW + 12 * s, cy, col);
        if (on) {
            kit_.underline()->SetStartPoint({tx, 0});
            kit_.underline()->SetEndPoint({tx + pos[i].w * 1.6f, 0});
            g.dc->FillRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(tx, cy + 22 * s, tx + pos[i].w, cy + 25.5f * s), 2 * s, 2 * s),
                kit_.underline());
        }
    }
    g.dc->PopAxisAlignedClip();
}

void MenuScreen::paintPreview(Gfx& g, const Card& c, const Row& r, double t) {
    const float s = c.s, cy = kit_.listBottom(c) + 41 * s, x1 = c.x1;
    const Font f = font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    const bool de = lang_ == "de";
    switch (r.kind) {
    case Kind::Stars:
        if (r.feature >= 0 || snap_.inWorld) stars(g, x1, cy, rowValue(r, t), 28 * s, 1, false);
        break;
    case Kind::Slider: {  // the game's value beside yours
        const Range rg = rangeOf(r);
        kit_.textMid(g, tr(L"Game") + L"  " + formatValue(rg.game, rg.unit, de), f, x1, cy, white(0.55f), 2);
        break;
    }
    case Kind::Live: {  // the game's own value now, whatever the row shows
        const int v = snap_.inWorld ? liveValue(snap_, r.live) : -1;
        if (v < 0) break;
        const Range rg = liveRange(snap_, r.live);
        const float bw = 150 * s;
        bar(g, x1 - bw, cy, bw, 8 * s, static_cast<float>(v - rg.lo) / std::max(1, rg.hi - rg.lo), rgba(kPink), white(0.16f));
        kit_.textMid(g, tr(L"Game") + L"  " + valueText(r, v), f, x1 - bw - 16 * s, cy, white(0.55f), 2);
        break;
    }
    case Kind::Action:
        if (!snap_.inWorld) break;
        if (r.act == Act::Heal && snap_.healthMax > 0) {
            const float bw = 90 * s;
            bar(g, x1 - bw, cy, bw, 8 * s, 1, green(), white(0.16f));
            kit_.textMid(g, L"→", f, x1 - bw - 14 * s, cy, white(0.6f), 2);
            bar(g, x1 - 2 * bw - 44 * s, cy, bw, 8 * s, snap_.health / snap_.healthMax, rgba(kPink), white(0.16f));
        } else if (r.act == Act::AddCash && snap_.cashKnown) {
            const long long before = cashAfter_ >= 0 ? cashBefore_ : snap_.cash;
            const long long after = cashAfter_ >= 0 ? cashAfter_ : snap_.cash + 250000;
            kit_.textMid(g, dollars(before, de) + L"  →  " + dollars(after, de), f, x1, cy, white(0.8f), 2);
        }
        break;
    default: break;
    }
}

void MenuScreen::paintCard(Gfx& g, float w, float h, double t, double dt) {
    const Card c = kit_.beginCard(g, w, h, amount_, t - openedAt_);
    const float s = c.s, x0 = c.x0, x1 = c.x1;
    // "MENU" beside the sign, lit with it.
    kit_.text(g, tr(L"MENU"), font(L"Bahnschrift", 22 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 5 * s),
              c.x + 196 * s, c.y + 71 * s, rgba(255, 150, 200, 0.85f * ignite(c.since - 0.3)));
    paintStatus(g, c);

    kit_.beginPage(g, c, t - pageAt_, pageDir_);
    if (page_ >= 0) kit_.backTitle(g, c, upper(tr(pages_[page_].name)), upper(tr(tabs_[tab_].name)));
    else paintTabs(g, c, t);

    auto& rs = rows();
    const float top = kit_.listTop(c), bottom = kit_.listBottom(c), view = bottom - top;
    std::vector<float> ys;
    float total = 0;
    for (const Row& r : rs) {
        ys.push_back(total);
        total += (r.kind == Kind::Header ? kHeadRowH : kSetRowH) * s;
    }
    auto rh = [&](size_t i) { return (rs[i].kind == Kind::Header ? kHeadRowH : kSetRowH) * s; };
    const int sel = sel_ >= 0 && sel_ < static_cast<int>(rs.size()) && selectable(rs[sel_]) ? sel_ : -1;
    if (sel >= 0) {
        const float above = sel > 0 && rs[sel - 1].kind == Kind::Header ? rh(sel - 1) : 0;
        kit_.scrollTo(list_, ys[sel], rh(sel), above, total, view, dt);
    } else {
        kit_.scrollTo(list_, -1, 0, 0, total, view, dt);
    }
    const float scroll = list_.scroll;
    kit_.beginList(g, c, list_, sel >= 0 ? top + ys[sel] - scroll : 0, sel >= 0 ? rh(sel) : 0, dt);
    auto onLightAt = [&](float y, float h2) { return kit_.onLight(list_, sel >= 0, y, h2); };

    const Font labelF = font(kUi, 27 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 380 * s);
    const Font valueF = font(kUi, 25 * s);
    const Font glyphF = font(kIcons, 20 * s);
    const bool stale = !snap_.inWorld;
    for (size_t i = 0; i < rs.size(); i++) {
        Row& r = rs[i];
        const float y = top + ys[i] - scroll, h2 = rh(i), cy = y + h2 / 2;
        if (y > bottom || y + h2 < top) continue;
        if (r.kind == Kind::Header) {
            kit_.text(g, upper(tr(r.label)), heading(27, s), x0, y + h2 - 40 * s, white(0.92f));
            continue;
        }
        const bool hl = onLightAt(y, h2), chosen = static_cast<int>(i) == sel;
        const D2D1_COLOR_F fg = hl ? ink() : white(), dim = hl ? ink(0.55f) : white(0.55f);
        const bool on = rowActive(r), noted = !r.note.empty() && (r.kind == Kind::Action || !shared_->want[kGod]);
        // Markers: pink while it acts, amber where it acts with a side effect (an action's: always).
        if (on && noted)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(amber(0.95f)));
        else if (on)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(rgba(kPink)));
        else if (r.kind == Kind::Action && noted)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 3.5f * s, 3.5f * s), kit_.solid(amber(0.9f)));
        kit_.textMid(g, tr(r.label), labelF, x0 + 4 * s, cy, fg);
        const bool typingHere = typing_ && chosen;
        const bool pinned = r.live >= 0 && shared_->pinned[r.live] != kUnpinned;
        switch (r.kind) {
        case Kind::Toggle: {
            const int v = rowValue(r, t);
            r.knob = approach(r.knob, v ? 1.f : 0.f, dt, 18);
            kit_.toggle(g, x1, cy, r.knob, hl);
            kit_.textMid(g, tr(v ? L"On" : L"Off"), valueF, x1 - 64 * s - 18 * s, cy, dim, 2);
            break;
        }
        case Kind::Choice: {
            const int n = static_cast<int>(r.options.size()), v = std::clamp(rowValue(r, t), 0, n - 1);
            kit_.choice(g, x1, cy, fg, dim, std::to_wstring(v + 1) + L" / " + std::to_wstring(n), tr(r.options[v]));
            break;
        }
        case Kind::Slider:
        case Kind::Live: {
            const Range rg = rangeOf(r);
            const int v = stale && r.live >= 0 ? -1 : rowValue(r, t);
            const float span = static_cast<float>(std::max(1, rg.hi - rg.lo));
            r.shown = approach(r.shown, v < 0 ? 0.f : clamp01((v - rg.lo) / span), dt, 20);
            const float mark = r.feature >= 0 ? clamp01((rg.game - rg.lo) / span) : -1.f;
            const std::wstring label = typingHere ? typed_ + L"|" : valueText(r, v);
            const float tl = kit_.slider(g, x1, cy, r.shown, hl, label, typingHere ? rgba(kPink) : fg, mark);
            if (pinned) pinMark(g, tl - 14 * s, cy, hl);
            break;
        }
        case Kind::Stars: {
            const int v = stale && r.live >= 0 ? 0 : rowValue(r, t);
            const float size = 26 * s;
            if (typingHere) {
                kit_.textMid(g, typed_ + L"|", valueF, x1, cy, rgba(kPink), 2);
            } else {
                stars(g, x1, cy, std::max(0, v), size, 1, hl, r.feature >= 0 ? kFeatureRange[r.feature].game : -1);
                if (pinned) pinMark(g, x1 - 5 * size * 1.18f - 12 * s, cy, hl);
            }
            break;
        }
        case Kind::Value:
            kit_.textMid(g, snap_.cashKnown ? dollars(snap_.cash, lang_ == "de") : L"–", valueF, x1, cy, fg, 2);
            break;
        case Kind::KeyBind: {
            const bool hot = capturing_ && chosen;
            const std::wstring label = hot ? tr(L"PRESS A KEY") : wide(vkLabel(openVk_));
            kit_.chip(g, label, x1, cy, hot ? kChipWaiting : hl ? kChipLight : kChipCard, t);
            break;
        }
        case Kind::Page:
            if (r.page == 0 && !vitalsKnown()) kit_.textMid(g, tr(L"not active"), valueF, x1, cy, dim, 2);
            else kit_.chevron(g, x1 - 10 * s, cy, dim);
            break;
        case Kind::Action: kit_.textMid(g, L"\xE768", glyphF, x1, cy, dim, 2); break;
        case Kind::Reset: kit_.textMid(g, L"\xE72C", glyphF, x1, cy, dim, 2); break;
        default: break;
        }
        if (i + 1 < rs.size() && rs[i + 1].kind != Kind::Header && !hl && !onLightAt(y + h2, h2))
            kit_.separator(g, x0, x1, y + h2);
    }
    kit_.endList(g, c, list_, total);

    // What the chosen row does.
    std::wstring title, meta, body, status = status_;
    D2D1_COLOR_F statusC = statusColor_;
    const Row* chosen = sel >= 0 ? &rs[sel] : nullptr;
    if (chosen) {
        const Row& r = *chosen;
        title = upper(tr(r.label));
        if (r.feature >= 0) meta = L"settings\\LuzMenu.ini  ·  player." + wide(kFeatureKeys[r.feature]);
        else if (r.live >= 0) meta = tr(L"Live from the game") + L"  ·  pin." + wide(kLiveKeys[r.live]);
        else if (!r.setting.empty()) meta = L"settings\\LuzMenu.ini  ·  " + wide(r.setting);
        else if (r.kind == Kind::Value) meta = tr(L"Live from the game");
        else if (r.kind == Kind::Action || r.kind == Kind::Reset) meta = tr(L"Action");
        body = tr(r.help);
        const bool game = tab_ == 0;
        if (capturing_) {
            status = tr(L"Press the key to use. Esc keeps the one it has.");
            statusC = white(0.7f);
        } else if (typing_) {
            status = tr(L"Type the value, 5 or Enter takes it, Esc drops it.");
            statusC = white(0.7f);
        } else if (status.empty() && game && !snap_.hasNatives) {
            status = tr(L"This LuzHook gives LuzMenu no natives");
            statusC = red();
        } else if (status.empty() && game && !snap_.inWorld) {
            status = tr(L"Waits until you are in the game");
            statusC = white(0.6f);
        } else if (status.empty() && r.live >= 0 && shared_->pinned[r.live] != kUnpinned) {
            status = tr(L"Pinned: the game can't change it");
            statusC = rgba(kPink);
        } else if (status.empty() && r.live == kStamina && snap_.staminaMax <= 0) {
            status = tr(L"The game gives no stamina to read; 5 still pins it full");
            statusC = white(0.6f);
        } else if (status.empty() && !r.note.empty() && rowActive(r) && !shared_->want[kGod]) {
            status = tr(r.note);
            statusC = amber();
        } else if (status.empty() && !r.note.empty() && r.kind == Kind::Action) {
            status = tr(r.note);
            statusC = amber();
        }
    }
    kit_.detail(g, c, title, meta, body, status, statusC);
    if (chosen) paintPreview(g, c, *chosen, t);

    kit_.endPage(g);

    std::vector<Hint> hints;
    const std::wstring openKey = wide(vkLabel(openVk_));
    if (capturing_) {
        hints.push_back({tr(L"KEEP"), L"ESC"});
    } else if (typing_) {
        hints.push_back({tr(L"TAKE"), L"5"});
        hints.push_back({tr(L"DROP"), L"ESC"});
    } else if (chosen) {
        const Row& r = *chosen;
        const bool pinned = r.live >= 0 && shared_->pinned[r.live] != kUnpinned;
        switch (r.kind) {
        case Kind::Toggle: hints.push_back({tr(L"SWITCH"), L"5"}); break;
        case Kind::Choice: hints.push_back({tr(L"CHANGE"), L"4  6"}); break;
        case Kind::Slider: hints.push_back({tr(L"CHANGE"), L"4  6"}); hints.push_back({tr(L"GAME"), L"DEL"}); break;
        case Kind::Stars:
        case Kind::Live:
            if (r.feature >= 0) {
                hints.push_back({tr(L"CHANGE"), L"4  6"});
                hints.push_back({tr(L"GAME"), L"DEL"});
            } else {
                if (r.settable) hints.push_back({tr(L"CHANGE"), L"4  6"});
                hints.push_back({tr(pinned ? L"UNPIN" : L"PIN"), L"5"});
            }
            break;
        case Kind::Action:
        case Kind::Reset: hints.push_back({tr(L"DO"), L"5"}); break;
        case Kind::Page:
            if (r.page != 0 || vitalsKnown()) hints.push_back({tr(L"OPEN"), L"5"});
            break;
        case Kind::KeyBind: hints.push_back({tr(L"CHANGE"), L"5"}); break;
        default: break;
        }
    }
    if (!capturing_ && !typing_) {
        if (page_ >= 0) hints.push_back({tr(L"BACK"), L"0"});
        else hints.push_back({tr(L"CLOSE"), openKey});
    }
    std::wstring always = hostName_ + (hostVersion_.empty() ? L"" : L" " + hostVersion_);
    always += L"  ·  LuzMenu " + std::wstring(kVersion);
    kit_.footer(g, c, hints, always, t);

    kit_.endCard(g);
}

}  // namespace luz::menu
