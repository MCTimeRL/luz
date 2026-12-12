// Neon signs, baked once on the GPU: a shape (text or lines) turned into two bitmaps, the tube lit (a white-hot
// core in its colour, in three glows) and the tube dark (coloured glass that catches a little light on its top edge).
// Drawing a sign is drawing the dark one and the lit one over it at any brightness, so flicker costs nothing.
#pragma once
#include <wrl/client.h>

#include <functional>
#include <string>

#include "ui/overlay.h"

namespace luz::ui {

struct Rgb {
    float r, g, b;  // 0..255
};

struct Sign {
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> lit, dark;
    float pad = 0;      // the shape is drawn at (pad, pad) in the bitmaps
    float width = 0;    // the shape's own size (for text: the layout's)
    float height = 0;

    explicit operator bool() const { return lit != nullptr; }
    // Draws the sign with its shape's top left at (x, y). BRIGHT 0..1 for the lit tube, DARK 0..1 for the dark one.
    void draw(ID2D1DeviceContext* dc, float x, float y, float bright, float dark = 1) const;
};

struct Font {
    const wchar_t* family = L"Bahnschrift";
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
    float size = 20;      // px
    float spacing = 0;    // px after every character
    float maxWidth = 0;   // >0: cut with an ellipsis past this (or wrap there)
    float maxHeight = 0;  // Limit wrapped text and trim the last visible line.
    bool wrap = false;    // wrap at maxWidth instead of cutting
};

// A text layout for FONT, letter spacing and trimming applied. KERN_AT >= 0 moves the characters after that index
// by KERN px (the z of "luz" towards its u).
Microsoft::WRL::ComPtr<IDWriteTextLayout> layoutText(Gfx& g, const std::wstring& text, const Font& font,
                                                     int kernAt = -1, float kern = 0);
// The width the layout's ink takes, without the spacing after the last character.
float textWidth(IDWriteTextLayout* layout, const Font& font);

// How the tube glows. SPILL scales the widest glow, the light the sign throws on what is around it; S is the
// screen's scale (height / 1440), as the glows are given at 1440p.
struct Glow {
    Rgb color;
    float spill = 1;
    float s = 1;
    bool darkTube = true;  // also bake the dark tube
};

// The header illustration, rendered once per device and scale.
enum class Sky;
Microsoft::WRL::ComPtr<ID2D1Bitmap1> bakeHorizon(Gfx& g, float scale, Sky sky, float wind = 0);

// Bakes TEXT in FONT.
bool bakeText(Gfx& g, const std::wstring& text, const Font& font, const Glow& glow, Sign& out, int kernAt = -1,
              float kern = 0);
// Bakes what DRAW draws (in white, with a brush it is given) in a W x H box.
bool bakeShape(Gfx& g, float w, float h, const std::function<void(ID2D1DeviceContext*, ID2D1Brush*)>& draw,
               const Glow& glow, Sign& out);
// A soft beam of COLOR: a W x H box blurred by SIGMA, at OPACITY. Drawn with Sign::draw(bright = 1).
bool bakeBeam(Gfx& g, float w, float h, float sigma, Rgb color, float opacity, Sign& out);

}  // namespace luz::ui
