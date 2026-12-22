// luzui: the pieces of the Luz card, drawn the same in Luz and LuzMenu. The card with its shadow, glass and the
// neon "luz"; tabs; the list's white highlight band, scrolling and edge fades; rows (switch, choice, slider, key
// chip, lettered chip); the detail area under the list; the key hints at the bottom; and the toast.
//
// A Kit holds what it made on the GPU (brushes, baked glows, text layouts). It lives on the render thread: call
// prepare() at the start of every paint, drop() when the device is lost.
#pragma once
#include <wrl/client.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "ui/neon.h"
#include "ui/overlay.h"
#include "ui/style.h"
#include "ui/visuals.h"

namespace luz::ui {

// Where the card is this frame, in client coordinates. X0..X1: the inside, within its padding.
struct Card {
    float s = 1;
    float x = 0, y = 0, r = 0, b = 0;
    float x0 = 0, x1 = 0;
    double since = 0;  // seconds since it opened (the sign's and the chips' ignition)
};

// A key hint at the bottom: WHAT it does on KEY's cap.
struct Hint {
    std::wstring what, key;
};

struct TabLabel {
    std::wstring name;
    Icon icon;
};

// Chip styles.
enum ChipStyle { kChipCard = 0, kChipLight = 1, kChipWaiting = 2, kChipWhite = 3, kChipClash = 4, kChipClashLight = 5 };

// A list's motion: how far it is scrolled, and where the highlight band is on its way to the chosen row.
struct ListMotion {
    float scroll = 0, hlY = -1, hlH = 0;
    void reset() {
        scroll = 0;
        hlY = -1;
    }
};

// Optional translator for every text drawn through a Kit: returns the replacement
// for EN, or nullptr to keep EN as it is. Set by the host before drawing.
using Translator = const wchar_t* (*)(const wchar_t*);
void setTranslator(Translator fn);

class Kit {
public:
    // Builds what is drawn with when the scale or the card's height changed. Every paint, first.
    Appearance look;
    void prepare(Gfx& g, float h);
    ID2D1Bitmap1* miniature(Gfx& g, Sky sky);
    void icon(Gfx& g, Icon id, float cx, float cy, float size, D2D1_COLOR_F color, bool filled = false);
    bool photo(Gfx& g, const std::wstring& path, D2D1_RECT_F dst, float alpha, bool park);
    bool logo(Gfx& g, const std::wstring& path, float x, float cy, bool enabled);
    void clearLogos() { logos_.clear(); }
    void welcome(Gfx& g, float w, double age, const std::wstring& title, const std::wstring& info,
                 const std::wstring& keys, bool warning);
    // Releases everything made on the device.
    void drop();
    float scale() const { return s_; }

    IDWriteTextLayout* layout(Gfx& g, const std::wstring& s, const Font& f);
    D2D1_SIZE_F size(Gfx& g, const std::wstring& s, const Font& f);
    // ALIGN: 0 left at X, 1 centred on X, 2 right at X.
    void text(Gfx& g, const std::wstring& s, const Font& f, float x, float y, D2D1_COLOR_F c, int align = 0);
    void textMid(Gfx& g, const std::wstring& s, const Font& f, float x, float cy, D2D1_COLOR_F c, int align = 0);
    ID2D1SolidColorBrush* solid(D2D1_COLOR_F c);

    // The card: opacity AMOUNT (0..1, eased in here), slid in from the right; shadow, glass, the sign's light and
    // the neon "luz". Pushes a layer: end with endCard.
    Card beginCard(Gfx& g, float w, float h, float amount, double since, const std::wstring& label);
    void endCard(Gfx& g);
    // The page inside the card: slides in from DIR's side over 0.24 s after it was entered (AGE seconds ago).
    void beginPage(Gfx& g, const Card& c, double age, int dir);
    void endPage(Gfx& g);

    // The tab names on the title line, the active one white and underlined, with the 7 and 9 chips at the right.
    int tabAt(float x, float y) const {
        for (int i = 0; i < int(tabHits_.size()); ++i) {
            const auto& r = tabHits_[i];
            if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) return i;
        }
        return -1;
    }
    void tabs(Gfx& g, const Card& c, const std::vector<TabLabel>& tabs, int active, double t);
    void section(Gfx& g, const Card& c, const std::wstring& title, float y, bool caution = false);
    // A title with a back arrow ("‹ LUZMENU"), and RIGHT text at the right end.
    void backTitle(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& right);

    // Where the list starts and ends.
    float listTop(const Card& c) const { return c.y + kListY * c.s; }
    float listBottom(const Card& c) const { return c.b - (kFootH + kDetailH) * c.s; }
    // Scrolls M so the chosen row (at SEL_Y, SEL_H in the list; ABOVE: the header above it, kept in view with it)
    // stays in view. TOTAL: the list's height. SEL_Y < 0: nothing chosen.
    void scrollTo(ListMotion& m, float selY, float selH, float above, float total, float view, double dt);
    // Clips to the list, and draws the highlight band towards the chosen row at TY, TH (TH <= 0: none).
    void beginList(Gfx& g, const Card& c, ListMotion& m, float ty, float th, double dt);
    // Whether a row at Y, RH is under the highlight band (draw it in ink then).
    bool onLight(const ListMotion& m, bool any, float y, float rh) const { return any && std::fabs(m.hlY - y) < rh * 0.5f; }
    // The fades where the list runs on past its edges; ends the clip.
    void endList(Gfx& g, const Card& c, const ListMotion& m, float total);

    // Row pieces. RIGHT, CY: the right end and the middle of the row.
    void toggle(Gfx& g, float right, float cy, float knob, bool onLight);
    float chip(Gfx& g, const std::wstring& label, float right, float cy, int style, double t);
    // A coloured chip with a letter (a mod, a profile), lit by K 0..1; LIT: the ignition (0..1). Returns its width.
    float letterChip(Gfx& g, float x, float cy, int color, float k, bool hl, const std::wstring& letter, float lit);
    // ‹ value  i / n ›: the arrows at the right, the count and the value left of them. KNOWN false: "?" for the
    // count (a value that is none of the options), still spaced as COUNT.
    void choice(Gfx& g, float right, float cy, D2D1_COLOR_F fg, D2D1_COLOR_F dim, const std::wstring& count,
                const std::wstring& value, bool known = true);
    // A slider at SHOWN 0..1, its value text at the right. MARK 0..1: a fine tick where the game's own value is
    // (< 0: none). Returns the track's left end.
    float slider(Gfx& g, float right, float cy, float shown, bool hl, const std::wstring& label, D2D1_COLOR_F fg,
                 float mark = -1);
    // A thin line between rows.
    void separator(Gfx& g, float x0, float x1, float y);
    // A small arrow pointing right (a row that opens a page) at X, CY.
    void chevron(Gfx& g, float x, float cy, D2D1_COLOR_F c);

    // Under the list: the chosen row's TITLE, underlined, META in small, BODY wrapped, STATUS at the bottom.
    void detail(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& meta, const std::wstring& body,
                const std::wstring& status, Tone tone, float previewWidth = 0);
    // The key hints at the bottom right; ALWAYS (the hook's and the app's version) at the left when there is room.
    void footer(Gfx& g, const Card& c, const std::vector<Hint>& hints, const std::wstring& always, double t);

    float toast(Gfx& g, float w, float y, double t, const Message& message, float hide);

    // The baked glows, for app-specific pieces.
    const Sign& chipGlow(int color) const { return chipGlow_[color]; }

private:
    std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<ID2D1Bitmap1>> logos_;
    Sky sky_ = Sky::Sunset;
    int alpha_ = -1;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> wind_[9];
    std::vector<D2D1_RECT_F> tabHits_;
    float s_ = 0, shadowH_ = 0, tabScroll_ = 0;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> horizon_, mini_[5];
    D2D1_MATRIX_3X2_F base_{};
    Sign logo_, logoSparks_, shadow_, chipGlow_[5], switchGlow_;
    // The wordmark with its top left at (x, y), as the old "luz" text sat there.
    void drawLogo(ID2D1DeviceContext* dc, float x, float y, float bright) const;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> card_, highlight_, underline_, fadeTop_, fadeBottom_;
    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> glow_;
    std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<IDWriteTextLayout>> layouts_;
};

}  // namespace luz::ui
