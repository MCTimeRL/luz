#include "menu/menu.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <map>

#include "core/keys.h"
#include "core/manifest.h"

namespace luz::menu {
namespace {

using namespace luz::ui;

constexpr const wchar_t* kVersion = L"0.1";

// LuzMenu's words in German. Anything not here stays English.
const std::map<std::wstring, std::wstring>& german() {
    static const std::map<std::wstring, std::wstring> t = {
        {L"MENU", L"MENÜ"},
        {L"Player", L"Spieler"},
        {L"Settings", L"Einstellungen"},
        {L"Protection", L"Schutz"},
        {L"Police", L"Polizei"},
        {L"Movement", L"Bewegung"},
        {L"Money", L"Geld"},
        {L"Character", L"Charakter"},
        {L"General", L"Allgemein"},
        {L"Keys", L"Tasten"},
        {L"Invincible", L"Unverwundbar"},
        {L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again.",
         L"Kein Schaden durch Schüsse, Stürze, Explosionen oder Feuer. Aus: wieder normal verwundbar."},
        {L"Heal", L"Heilen"},
        {L"Health and all six vitals full. The preview shows your health now and after.",
         L"Gesundheit und alle sechs Werte voll. Die Vorschau zeigt die Gesundheit jetzt und danach."},
        {L"Stay on your feet", L"Nicht umfallen"},
        {L"Hits and shoves don't knock you over.", L"Treffer und Stöße werfen dich nicht um."},
        {L"Invisible", L"Unsichtbar"},
        {L"You are not drawn, so nobody sees you.", L"Du wirst nicht gezeichnet, niemand sieht dich."},
        {L"Never wanted", L"Nie gesucht"},
        {L"Your wanted level stays at 0, whatever you do. Off: the previous maximum applies again.",
         L"Die Fahndung bleibt bei 0, was du auch tust. Aus: die vorherige Höchststufe gilt wieder."},
        {L"Wanted level", L"Fahndungslevel"},
        {L"Sets the wanted level at once: 4 and 6 take a star off or add one.",
         L"Setzt die Fahndung sofort: 4 und 6 nehmen einen Stern weg oder geben einen dazu."},
        {L"Locked while Never wanted is on", L"Gesperrt, solange „Nie gesucht“ an ist"},
        {L"Police ignore you", L"Polizei ignoriert dich"},
        {L"Police officers don't react to you, even while you are wanted.",
         L"Polizisten reagieren nicht auf dich, auch wenn du gesucht wirst."},
        {L"Everyone ignores you", L"Alle ignorieren dich"},
        {L"Passers-by and gangs don't react to you either.", L"Auch Passanten und Gangs reagieren nicht auf dich."},
        {L"Unlimited stamina", L"Unendlich Ausdauer"},
        {L"Run, swim and climb without tiring.", L"Rennen, Schwimmen und Klettern ohne Erschöpfung."},
        {L"Run", L"Rennen"},
        {L"How fast you run: Off, or up to three times as fast. The preview shows the speed.",
         L"Wie schnell du rennst: Aus oder bis zu dreimal so schnell. Die Vorschau zeigt das Tempo."},
        {L"Super jump", L"Supersprung"},
        {L"Far higher jumps.", L"Viel höhere Sprünge."},
        {L"With Invincible off, a high landing can hurt", L"Ohne Unverwundbar kann eine hohe Landung wehtun"},
        {L"Hold in place", L"Festhalten"},
        {L"You stay where you are; nothing can move you. Never on at the next start.",
         L"Du bleibst, wo du bist; nichts kann dich bewegen. Beim nächsten Start nie an."},
        {L"Launch up", L"Hochschleudern"},
        {L"Throws you 25 m into the air.", L"Wirft dich 25 m in die Luft."},
        {L"With Invincible off, the fall can hurt", L"Ohne Unverwundbar kann der Sturz wehtun"},
        {L"Cash", L"Bargeld"},
        {L"What you carry now.", L"Was du gerade bei dir hast."},
        {L"+$250,000", L"+250.000 $"},
        {L"The game's own cash cheat. The preview shows your cash now and after.",
         L"Der Geld-Cheat des Spiels. Die Vorschau zeigt dein Bargeld jetzt und danach."},
        {L"Counts in your story save", L"Zählt in deinem Story-Spielstand"},
        {L"Bring the other character", L"Anderen Charakter herholen"},
        {L"Brings Jason or Lucia, whoever you aren't playing, to you.",
         L"Holt Jason oder Lucia, wen du gerade nicht spielst, zu dir."},
        {L"Reset this tab", L"Diesen Tab zurücksetzen"},
        {L"Switches off everything on this tab and gives the game its own values back.",
         L"Schaltet alles in diesem Tab aus und gibt dem Spiel seine eigenen Werte zurück."},
        {L"Language", L"Sprache"},
        {L"The language of LuzMenu. Automatic follows Windows.", L"Die Sprache von LuzMenu. Automatisch folgt Windows."},
        {L"Automatic", L"Automatisch"},
        {L"Restore at start", L"Beim Start wiederherstellen"},
        {L"Switches that were on are on again at the next start (Hold in place never is).",
         L"Schalter, die an waren, sind beim nächsten Start wieder an (Festhalten nie)."},
        {L"Open LuzMenu", L"LuzMenu öffnen"},
        {L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.",
         L"Öffnet und schließt LuzMenu. Luz warnt, wenn eine andere Mod dieselbe Taste nutzt."},
        {L"On", L"An"},
        {L"Off", L"Aus"},
        {L"NONE", L"KEINE"},
        {L"PRESS A KEY", L"TASTE DRÜCKEN"},
        {L"Press the key to use. Esc keeps the one it has.", L"Drück die neue Taste. Esc behält die alte."},
        {L"Action", L"Aktion"},
        {L"Live from the game", L"Live aus dem Spiel"},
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
        {L"Everything on this tab is off", L"Alles in diesem Tab ist aus"},
        {L"Applied", L"Übernommen"},
        {L"Could not write LuzMenu.ini", L"LuzMenu.ini ließ sich nicht schreiben"},
        {L"SWITCH", L"SCHALTEN"},
        {L"CHANGE", L"ÄNDERN"},
        {L"DO", L"AUSFÜHREN"},
        {L"CLOSE", L"SCHLIESSEN"},
        {L"KEEP", L"BEHALTEN"},
        {L"TABS", L"TABS"},
    };
    return t;
}

const char* kLangValues[] = {"auto", "en", "de"};

}  // namespace

// ---- Start ------------------------------------------------------------------------------------------------------

MenuScreen::MenuScreen(std::wstring dir, std::wstring hostName, std::wstring hostVersion, Shared* shared)
    : dir_(std::move(dir)), hostName_(std::move(hostName)), hostVersion_(std::move(hostVersion)), shared_(shared) {
    CreateDirectoryW((dir_ + L"\\settings").c_str(), nullptr);
    ini_ = dir_ + L"\\settings\\LuzMenu.ini";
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
    auto toggle = [](int f, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r;
        r.kind = Kind::Toggle;
        r.feature = f;
        r.label = label;
        r.help = help;
        r.note = note;
        return r;
    };
    auto action = [](Act a, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r;
        r.kind = Kind::Action;
        r.act = a;
        r.label = label;
        r.help = help;
        r.note = note;
        return r;
    };
    Tab player{L"Player", L'\xE77B', {}};
    auto& p = player.rows;
    p.push_back(header(L"Protection"));
    p.push_back(toggle(kGod, L"Invincible",
                       L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again."));
    p.push_back(action(Act::Heal, L"Heal", L"Health and all six vitals full. The preview shows your health now and after."));
    p.push_back(toggle(kNoRagdoll, L"Stay on your feet", L"Hits and shoves don't knock you over."));
    p.push_back(toggle(kInvisible, L"Invisible", L"You are not drawn, so nobody sees you."));
    p.push_back(header(L"Police"));
    p.push_back(toggle(kNeverWanted, L"Never wanted",
                       L"Your wanted level stays at 0, whatever you do. Off: the previous maximum applies again."));
    {
        Row r;
        r.kind = Kind::Stars;
        r.label = L"Wanted level";
        r.help = L"Sets the wanted level at once: 4 and 6 take a star off or add one.";
        p.push_back(r);
    }
    p.push_back(toggle(kPoliceIgnore, L"Police ignore you", L"Police officers don't react to you, even while you are wanted."));
    p.push_back(toggle(kEveryoneIgnore, L"Everyone ignores you", L"Passers-by and gangs don't react to you either."));
    p.push_back(header(L"Movement"));
    p.push_back(toggle(kStamina, L"Unlimited stamina", L"Run, swim and climb without tiring."));
    {
        Row r;
        r.kind = Kind::Steps;
        r.feature = kRun;
        r.label = L"Run";
        r.help = L"How fast you run: Off, or up to three times as fast. The preview shows the speed.";
        for (int i = 0; i < kRunSteps; i++) r.options.push_back(runLabel(i));
        p.push_back(r);
    }
    p.push_back(toggle(kSuperJump, L"Super jump", L"Far higher jumps.", L"With Invincible off, a high landing can hurt"));
    p.push_back(toggle(kFreeze, L"Hold in place",
                       L"You stay where you are; nothing can move you. Never on at the next start."));
    p.push_back(action(Act::Launch, L"Launch up", L"Throws you 25 m into the air.", L"With Invincible off, the fall can hurt"));
    p.push_back(header(L"Money"));
    {
        Row r;
        r.kind = Kind::Value;
        r.label = L"Cash";
        r.help = L"What you carry now.";
        p.push_back(r);
    }
    p.push_back(action(Act::AddCash, L"+$250,000", L"The game's own cash cheat. The preview shows your cash now and after.",
                       L"Counts in your story save"));
    p.push_back(header(L"Character"));
    p.push_back(action(Act::BringOther, L"Bring the other character",
                       L"Brings Jason or Lucia, whoever you aren't playing, to you."));
    {
        Row r;
        r.kind = Kind::Reset;
        r.label = L"Reset this tab";
        r.help = L"Switches off everything on this tab and gives the game its own values back.";
        p.push_back(r);
    }

    Tab settings{L"Settings", L'\xE713', {}};
    auto& s = settings.rows;
    s.push_back(header(L"General"));
    {
        Row r;
        r.kind = Kind::Choice;
        r.label = L"Language";
        r.help = L"The language of LuzMenu. Automatic follows Windows.";
        r.setting = "luzmenu.language";
        r.options = {L"Automatic", L"English", L"Deutsch"};
        s.push_back(r);
    }
    {
        Row r = toggle(-1, L"Restore at start",
                       L"Switches that were on are on again at the next start (Hold in place never is).");
        r.setting = "luzmenu.restore";
        s.push_back(r);
    }
    s.push_back(header(L"Keys"));
    {
        Row r;
        r.kind = Kind::KeyBind;
        r.label = L"Open LuzMenu";
        r.help = L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.";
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
    for (int f = 0; f < kFeatureCount; f++) {
        int v = atoi(iniGet(ini_, std::string("player.") + kFeatureKeys[f], "0").c_str());
        if (f == kRun) v = std::clamp(v, 0, kRunSteps - 1);
        else v = v ? 1 : 0;
        if (atStart && (!restore_ || !kRestored[f])) v = 0;
        shared_->want[f] = v;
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

bool MenuScreen::selectable(const Row& r) const { return r.kind != Kind::Header; }

void MenuScreen::moveSel(int dir) {
    status_.clear();
    auto& rows = tabs_[tab_].rows;
    const int n = static_cast<int>(rows.size());
    for (int i = 1; i <= n; i++) {
        int j = ((sel_ + dir * i) % n + n) % n;
        if (selectable(rows[j])) {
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

void MenuScreen::setFeature(int f, int v) {
    shared_->want[f] = v;
    if (!iniSet(ini_, std::string("player.") + kFeatureKeys[f], std::to_string(v))) {
        status_ = tr(L"Could not write LuzMenu.ini");
        statusColor_ = red();
    }
    noteOwnWrite();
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

int MenuScreen::rowValue(const Row& r) const {
    if (r.feature >= 0) return shared_->want[r.feature];
    if (r.setting == "luzmenu.restore") return restore_ ? 1 : 0;
    if (r.setting == "luzmenu.language") {
        for (int i = 0; i < 3; i++)
            if (langSetting_ == kLangValues[i]) return i;
    }
    return 0;
}

bool MenuScreen::rowActive(const Row& r) const {
    return (r.kind == Kind::Toggle || r.kind == Kind::Steps) && r.feature >= 0 && shared_->want[r.feature] > 0;
}

void MenuScreen::change(Row& r, int dir, double t) {
    switch (r.kind) {
    case Kind::Toggle: {
        const int now = rowValue(r);
        const int v = dir == 0 ? !now : dir > 0 ? 1 : 0;
        if (v == now) return;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setSetting(r, v ? "1" : "0");
        break;
    }
    case Kind::Steps: {
        const int n = static_cast<int>(r.options.size());
        int v = rowValue(r) + (dir == 0 ? 1 : dir);
        v = dir == 0 ? v % n : std::clamp(v, 0, n - 1);
        if (v != rowValue(r)) setFeature(r.feature, v);
        break;
    }
    case Kind::Choice: {
        const int n = static_cast<int>(r.options.size());
        const int v = ((rowValue(r) + (dir == 0 ? 1 : dir)) % n + n) % n;
        setSetting(r, kLangValues[v]);
        break;
    }
    case Kind::Stars: {
        if (shared_->want[kNeverWanted]) {
            say(tr(L"Locked while Never wanted is on"), amber(), t);
            return;
        }
        const int now = pendingWanted_ >= 0 && t - pendingWantedAt_ < 1.5 ? pendingWanted_ : snap_.wanted;
        const int v = std::clamp(now + (dir == 0 ? 1 : dir), 0, 5);
        if (dir == 0 && now == 5) {
            pendingWanted_ = 0;
        } else {
            if (v == now) return;
            pendingWanted_ = v;
        }
        pendingWantedAt_ = t;
        shared_->post({Act::SetWanted, pendingWanted_});
        break;
    }
    default: break;
    }
}

void MenuScreen::onKey(Key k, int vk, double t) {
    if (!isOpen_) return;
    auto& rows = tabs_[tab_].rows;
    if ((k == Key::TabPrev || k == Key::TabNext) && !capturing_) {
        const int n = static_cast<int>(tabs_.size());
        tab_ = (tab_ + (k == Key::TabNext ? 1 : n - 1)) % n;
        pageAt_ = t;
        pageDir_ = k == Key::TabNext ? 1 : -1;
        list_.reset();
        status_.clear();
        sel_ = 0;
        moveSel(1);
        return;
    }
    if (sel_ >= static_cast<int>(rows.size())) return;
    Row& r = rows[sel_];
    if (k == Key::Capture) {
        capturing_ = false;
        if (vk == VK_ESCAPE || vk == VK_BACK || vk == VK_GAMEPAD_B || vk == 0) return;
        setSetting(r, vkName(vk));
        return;
    }
    switch (k) {
    case Key::Up: moveSel(-1); return;
    case Key::Down: moveSel(1); return;
    case Key::Back: want_ = false; return;
    case Key::Left: change(r, -1, t); return;
    case Key::Right: change(r, 1, t); return;
    case Key::Select: break;
    default: return;
    }
    switch (r.kind) {
    case Kind::Action:
        if (r.act == Act::Heal) healthBefore_ = snap_.health;
        if (r.act == Act::AddCash) cashBefore_ = snap_.cash, cashAfter_ = -1;
        shared_->post({r.act, 0});
        break;
    case Kind::Reset:
        for (const Row& x : rows)
            if (x.feature >= 0 && shared_->want[x.feature]) setFeature(x.feature, 0);
        say(tr(L"Everything on this tab is off"), green(), t);
        break;
    case Kind::KeyBind: capturing_ = true; break;
    default: change(r, 0, t); break;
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
        if (sel_ >= static_cast<int>(tabs_[tab_].rows.size()) || !selectable(tabs_[tab_].rows[sel_])) moveSel(1);
        cardLock_.claim();  // Luz closes
    } else if (!want_ && isOpen_) {
        isOpen_ = false;
        capturing_ = false;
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

// Five stars ending at RIGHT, LIT of them lit.
void MenuScreen::stars(Gfx& g, float right, float cy, int lit, float size, float alpha, bool onLight) {
    const Font f = font(kIcons, size);
    const float step = size * 1.18f;
    for (int i = 0; i < 5; i++) {
        const float x = right - (5 - i) * step + (step - size) / 2;
        const bool on = i < lit;
        D2D1_COLOR_F c = on ? rgba(kPink, alpha) : onLight ? ink(0.22f * alpha) : white(0.22f * alpha);
        kit_.textMid(g, on ? L"\xE735" : L"\xE734", f, x, cy, c);
    }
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

void MenuScreen::paintPreview(Gfx& g, const Card& c, const Row& r) {
    const float s = c.s, cy = kit_.listBottom(c) + 41 * s, x1 = c.x1;
    const Font f = font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    if (!snap_.inWorld && r.kind != Kind::Steps) return;
    switch (r.kind) {
    case Kind::Stars: {
        const bool locked = shared_->want[kNeverWanted] != 0;
        stars(g, x1, cy, locked ? 0 : snap_.wanted, 28 * s, locked ? 0.4f : 1, false);
        break;
    }
    case Kind::Steps: {  // the run speed: a segment per step
        const int n = static_cast<int>(r.options.size()) - 1, v = shared_->want[r.feature];
        const float sw = 26 * s, gap = 6 * s;
        for (int i = 0; i < n; i++) {
            const float x = x1 - (n - i) * (sw + gap) + gap;
            g.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, cy - 7 * s, x + sw, cy + 7 * s), 3 * s, 3 * s),
                                       kit_.solid(i < v ? rgba(kPink) : white(0.14f)));
        }
        break;
    }
    case Kind::Action:
        if (r.act == Act::Heal && snap_.healthMax > 0) {
            const float bw = 90 * s;
            bar(g, x1 - bw, cy, bw, 8 * s, 1, green(), white(0.16f));
            kit_.textMid(g, L"→", f, x1 - bw - 14 * s, cy, white(0.6f), 2);
            bar(g, x1 - 2 * bw - 44 * s, cy, bw, 8 * s, snap_.health / snap_.healthMax, rgba(kPink), white(0.16f));
        } else if (r.act == Act::AddCash && snap_.cashKnown) {
            const long long before = cashAfter_ >= 0 ? cashBefore_ : snap_.cash;
            const long long after = cashAfter_ >= 0 ? cashAfter_ : snap_.cash + 250000;
            kit_.textMid(g, dollars(before, lang_ == "de") + L"  →  " + dollars(after, lang_ == "de"), f, x1, cy, white(0.8f), 2);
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
    paintTabs(g, c, t);

    auto& rows = tabs_[tab_].rows;
    const float top = kit_.listTop(c), bottom = kit_.listBottom(c), view = bottom - top;
    std::vector<float> ys;
    float total = 0;
    for (const Row& r : rows) {
        ys.push_back(total);
        total += (r.kind == Kind::Header ? kHeadRowH : kSetRowH) * s;
    }
    auto rh = [&](size_t i) { return (rows[i].kind == Kind::Header ? kHeadRowH : kSetRowH) * s; };
    const int sel = sel_ < static_cast<int>(rows.size()) && selectable(rows[sel_]) ? sel_ : -1;
    if (sel >= 0) {
        const float above = sel > 0 && rows[sel - 1].kind == Kind::Header ? rh(sel - 1) : 0;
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
    for (size_t i = 0; i < rows.size(); i++) {
        Row& r = rows[i];
        const float y = top + ys[i] - scroll, h2 = rh(i), cy = y + h2 / 2;
        if (y > bottom || y + h2 < top) continue;
        if (r.kind == Kind::Header) {
            kit_.text(g, upper(tr(r.label)), heading(27, s), x0, y + h2 - 40 * s, white(0.92f));
            continue;
        }
        const bool hl = onLightAt(y, h2);
        const D2D1_COLOR_F fg = hl ? ink() : white(), dim = hl ? ink(0.55f) : white(0.55f);
        // Markers: pink while it acts, amber where it has a side effect.
        if (rowActive(r))
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(rgba(kPink)));
        else if (!r.note.empty())
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 3.5f * s, 3.5f * s), kit_.solid(amber(0.9f)));
        kit_.textMid(g, tr(r.label), labelF, x0 + 4 * s, cy, fg);
        switch (r.kind) {
        case Kind::Toggle: {
            const int v = rowValue(r);
            r.knob = approach(r.knob, v ? 1.f : 0.f, dt, 18);
            kit_.toggle(g, x1, cy, r.knob, hl);
            kit_.textMid(g, tr(v ? L"On" : L"Off"), valueF, x1 - 64 * s - 18 * s, cy, dim, 2);
            break;
        }
        case Kind::Steps: {
            const int n = static_cast<int>(r.options.size()), v = rowValue(r);
            r.shown = approach(r.shown, n > 1 ? static_cast<float>(v) / (n - 1) : 0.f, dt, 20);
            kit_.slider(g, x1, cy, r.shown, hl, v == 0 ? tr(L"Off") : r.options[v], fg);
            break;
        }
        case Kind::Stars: {
            const bool locked = shared_->want[kNeverWanted] != 0;
            const int lit = pendingWanted_ >= 0 && t - pendingWantedAt_ < 1.5 ? pendingWanted_ : snap_.wanted;
            stars(g, x1, cy, locked || stale ? 0 : lit, 26 * s, locked ? 0.45f : 1, hl);
            break;
        }
        case Kind::Value:
            kit_.textMid(g, snap_.cashKnown ? dollars(snap_.cash, lang_ == "de") : L"–", valueF, x1, cy, fg, 2);
            break;
        case Kind::Choice: {
            const int n = static_cast<int>(r.options.size()), v = rowValue(r);
            kit_.choice(g, x1, cy, fg, dim, std::to_wstring(v + 1) + L" / " + std::to_wstring(n), tr(r.options[v]));
            break;
        }
        case Kind::KeyBind: {
            const bool hot = capturing_ && static_cast<int>(i) == sel_;
            const std::wstring label = hot ? tr(L"PRESS A KEY") : wide(vkLabel(openVk_));
            kit_.chip(g, label, x1, cy, hot ? kChipWaiting : hl ? kChipLight : kChipCard, t);
            break;
        }
        case Kind::Action: kit_.textMid(g, L"\xE768", glyphF, x1, cy, dim, 2); break;
        case Kind::Reset: kit_.textMid(g, L"\xE72C", glyphF, x1, cy, dim, 2); break;
        default: break;
        }
        if (i + 1 < rows.size() && rows[i + 1].kind != Kind::Header && !hl && !onLightAt(y + h2, h2))
            kit_.separator(g, x0, x1, y + h2);
    }
    kit_.endList(g, c, list_, total);

    // What the chosen row does.
    std::wstring title, meta, body, status = status_;
    D2D1_COLOR_F statusC = statusColor_;
    if (sel >= 0) {
        const Row& r = rows[sel];
        title = upper(tr(r.label));
        if (r.feature >= 0) meta = L"settings\\LuzMenu.ini  ·  player." + wide(kFeatureKeys[r.feature]);
        else if (!r.setting.empty()) meta = L"settings\\LuzMenu.ini  ·  " + wide(r.setting);
        else if (r.kind == Kind::Value || r.kind == Kind::Stars) meta = tr(L"Live from the game");
        else meta = tr(L"Action");
        body = tr(r.help);
        const bool game = tab_ == 0;
        if (capturing_) {
            status = tr(L"Press the key to use. Esc keeps the one it has.");
            statusC = white(0.7f);
        } else if (status.empty() && game && !snap_.hasNatives) {
            status = tr(L"This LuzHook gives LuzMenu no natives");
            statusC = red();
        } else if (status.empty() && game && !snap_.inWorld) {
            status = tr(L"Waits until you are in the game");
            statusC = white(0.6f);
        } else if (status.empty() && r.kind == Kind::Stars && shared_->want[kNeverWanted]) {
            status = tr(L"Locked while Never wanted is on");
            statusC = amber();
        } else if (status.empty() && !r.note.empty()) {
            status = tr(r.note);
            statusC = amber();
        }
    }
    kit_.detail(g, c, title, meta, body, status, statusC);
    if (sel >= 0) paintPreview(g, c, rows[sel]);

    kit_.endPage(g);

    std::vector<Hint> hints;
    const std::wstring openKey = wide(vkLabel(openVk_));
    if (capturing_) {
        hints.push_back({tr(L"KEEP"), L"ESC"});
    } else if (sel >= 0) {
        switch (rows[sel].kind) {
        case Kind::Toggle: hints.push_back({tr(L"SWITCH"), L"5"}); break;
        case Kind::Steps:
        case Kind::Stars:
        case Kind::Choice: hints.push_back({tr(L"CHANGE"), L"4  6"}); break;
        case Kind::Action:
        case Kind::Reset: hints.push_back({tr(L"DO"), L"5"}); break;
        case Kind::KeyBind: hints.push_back({tr(L"CHANGE"), L"5"}); break;
        default: break;
        }
    }
    if (!capturing_) hints.push_back({tr(L"CLOSE"), openKey});
    std::wstring always = hostName_ + (hostVersion_.empty() ? L"" : L" " + hostVersion_);
    always += L"  ·  LuzMenu " + std::wstring(kVersion);
    kit_.footer(g, c, hints, always, t);

    kit_.endCard(g);
}

}  // namespace luz::menu
