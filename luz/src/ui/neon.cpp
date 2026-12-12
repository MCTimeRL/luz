#include "ui/neon.h"
#include "ui/visuals.h"

#include <d2d1effects.h>

#include <algorithm>
#include <cmath>

using Microsoft::WRL::ComPtr;

namespace luz::ui {
namespace {

ComPtr<ID2D1Bitmap1> newTarget(ID2D1DeviceContext* dc, float w, float h) {
    ComPtr<ID2D1Bitmap1> b;
    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96,
        96);
    UINT32 bw = static_cast<UINT32>(std::ceil(std::max(1.f, w))), bh = static_cast<UINT32>(std::ceil(std::max(1.f, h)));
    if (FAILED(dc->CreateBitmap(D2D1::SizeU(bw, bh), nullptr, 0, &props, &b))) return nullptr;
    return b;
}

// MASK (white where the shape is) in COLOR, its alpha times K, blurred by SIGMA (0: not blurred).
ComPtr<ID2D1Effect> tinted(ID2D1DeviceContext* dc, ID2D1Image* mask, Rgb color, float k, float sigma) {
    ComPtr<ID2D1Effect> cm;
    if (FAILED(dc->CreateEffect(CLSID_D2D1ColorMatrix, &cm))) return nullptr;
    if (sigma > 0) {
        ComPtr<ID2D1Effect> blur;
        if (FAILED(dc->CreateEffect(CLSID_D2D1GaussianBlur, &blur))) return nullptr;
        blur->SetInput(0, mask);
        blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, sigma);
        blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_SOFT);
        cm->SetInputEffect(0, blur.Get());
    } else {
        cm->SetInput(0, mask);
    }
    D2D1_MATRIX_5X4_F m{};
    m._44 = k;
    m._51 = color.r / 255.f;
    m._52 = color.g / 255.f;
    m._53 = color.b / 255.f;
    cm->SetValue(D2D1_COLORMATRIX_PROP_COLOR_MATRIX, m);
    cm->SetValue(D2D1_COLORMATRIX_PROP_CLAMP_OUTPUT, TRUE);
    return cm;
}

// Turns MASK into the sign's two bitmaps. The device context is in a draw (BeginDraw) or not; its target and
// transform are as they were when this returns.
bool bake(Gfx& g, ID2D1Bitmap1* mask, float bw, float bh, const Glow& glow, Sign& out) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = glow.s;
    const Rgb c = glow.color;
    const Rgb core{c.r + (255 - c.r) * 0.72f, c.g + (255 - c.g) * 0.72f, c.b + (255 - c.b) * 0.72f};

    out.lit = newTarget(dc, bw, bh);
    if (!out.lit) return false;
    dc->SetTarget(out.lit.Get());
    dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    const struct {
        float sigma, k;
    } layers[] = {{60 * s, 2.2f * glow.spill}, {16 * s, 1.8f}, {4 * s, 1.6f}};
    for (const auto& l : layers) {
        if (l.k <= 0) continue;
        if (auto e = tinted(dc, mask, c, l.k, l.sigma)) dc->DrawImage(e.Get());
    }
    if (auto e = tinted(dc, mask, core, 1, 0)) dc->DrawImage(e.Get());

    if (glow.darkTube) {
        const Rgb dark{c.r * 0.30f + 34, c.g * 0.30f + 34, c.b * 0.30f + 34};
        ComPtr<ID2D1Bitmap1> edge = newTarget(dc, bw, bh);
        out.dark = newTarget(dc, bw, bh);
        if (!edge || !out.dark) return false;
        // The top edge of the glass: the shape, less itself moved down a little.
        dc->SetTarget(edge.Get());
        dc->Clear(D2D1::ColorF(0, 0, 0, 0));
        if (auto e = tinted(dc, mask, Rgb{220, 210, 245}, 0.6f, 0)) dc->DrawImage(e.Get());
        D2D1_POINT_2F down{0, 2 * s};
        dc->DrawImage(mask, &down, nullptr, D2D1_INTERPOLATION_MODE_LINEAR, D2D1_COMPOSITE_MODE_DESTINATION_OUT);
        dc->SetTarget(out.dark.Get());
        dc->Clear(D2D1::ColorF(0, 0, 0, 0));
        if (auto e = tinted(dc, mask, dark, 0.95f, 0)) dc->DrawImage(e.Get());
        dc->DrawImage(edge.Get());
    }
    return true;
}

// Runs DRAW with the context's target set to a new bitmap of BW x BH, cleared, no transform; puts it all back after.
template <class F>
ComPtr<ID2D1Bitmap1> drawInto(ID2D1DeviceContext* dc, float bw, float bh, F&& draw) {
    ComPtr<ID2D1Bitmap1> b = newTarget(dc, bw, bh);
    if (!b) return nullptr;
    dc->SetTarget(b.Get());
    dc->SetTransform(D2D1::Matrix3x2F::Identity());
    dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    draw();
    return b;
}

struct Saved {
    ID2D1DeviceContext* dc;
    ComPtr<ID2D1Image> target;
    D2D1_MATRIX_3X2_F transform;
    explicit Saved(ID2D1DeviceContext* d) : dc(d) {
        dc->GetTarget(&target);
        dc->GetTransform(&transform);
    }
    ~Saved() {
        dc->SetTarget(target.Get());
        dc->SetTransform(transform);
    }
};

}  // namespace

void Sign::draw(ID2D1DeviceContext* dc, float x, float y, float bright, float darkOpacity) const {
    if (!lit) return;
    D2D1_SIZE_F sz = lit->GetSize();
    D2D1_RECT_F r = D2D1::RectF(x - pad, y - pad, x - pad + sz.width, y - pad + sz.height);
    if (dark && darkOpacity > 0.003f) dc->DrawBitmap(dark.Get(), r, std::min(1.f, darkOpacity));
    if (bright > 0.003f) dc->DrawBitmap(lit.Get(), r, std::min(1.f, bright));
}

ComPtr<IDWriteTextLayout> layoutText(Gfx& g, const std::wstring& text, const Font& font, int kernAt, float kern) {
    ComPtr<IDWriteTextFormat> fmt;
    if (FAILED(g.dw->CreateTextFormat(font.family, nullptr, font.weight, DWRITE_FONT_STYLE_NORMAL, font.stretch,
                                      font.size, L"en-us", &fmt)))
        return nullptr;
    fmt->SetWordWrapping(font.wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    const float maxW = font.maxWidth > 0 ? font.maxWidth : 8192.f;
    if (font.maxWidth > 0 && (!font.wrap || font.maxHeight > 0)) {
        ComPtr<IDWriteInlineObject> ellipsis;
        g.dw->CreateEllipsisTrimmingSign(fmt.Get(), &ellipsis);
        DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        fmt->SetTrimming(&trim, ellipsis.Get());
    }
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(g.dw->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), fmt.Get(), maxW,
                                      font.maxHeight > 0 ? font.maxHeight : font.wrap ? font.size * 40 : font.size * 2, &layout)))
        return nullptr;
    ComPtr<IDWriteTextLayout1> l1;
    if (SUCCEEDED(layout.As(&l1))) {
        if (font.spacing != 0)
            l1->SetCharacterSpacing(0, font.spacing, 0, DWRITE_TEXT_RANGE{0, static_cast<UINT32>(text.size())});
        if (kernAt >= 0 && kernAt < static_cast<int>(text.size()))
            l1->SetCharacterSpacing(0, font.spacing + kern, 0, DWRITE_TEXT_RANGE{static_cast<UINT32>(kernAt), 1});
    }
    return layout;
}

float textWidth(IDWriteTextLayout* layout, const Font& font) {
    DWRITE_TEXT_METRICS m{};
    if (!layout || FAILED(layout->GetMetrics(&m))) return 0;
    return std::max(0.f, m.widthIncludingTrailingWhitespace - font.spacing);
}

// A small print behind the wordmark and the live readout. Work in design coordinates so the
// silhouettes and their fine details are rasterised at the actual display resolution.
ComPtr<ID2D1Bitmap1> bakeHorizon(Gfx& g, float s, Sky sky, float wind) {
    auto* dc = g.dc;
    Saved saved(dc);
    ComPtr<ID2D1SolidColorBrush> brush;
    if (FAILED(dc->CreateSolidColorBrush(D2D1::ColorF(0), &brush))) return nullptr;
    return drawInto(dc, 780 * s, 132 * s, [&] {
        dc->SetTransform(D2D1::Matrix3x2F::Scale(s, s));
        const auto night = D2D1::ColorF(0x17142C);
        const auto sun = D2D1::Ellipse({398, 89}, 60, 60);
        if (sky==Sky::Night || sky==Sky::Dusk) {
            for (int i=0; i<36; ++i) {
                const float r = (i%3==0 ? 1.4f : 0.8f);
                brush->SetColor(D2D1::ColorF(0xE2EAFF,0.82f));
                dc->FillEllipse(D2D1::Ellipse({240.f+(i*91)%322,9.f+(i*i*31)%64},r,r),brush.Get());
            }
        }
        if (sky==Sky::Night) {
            brush->SetColor(D2D1::ColorF(0xF5E9FF));
            dc->FillEllipse(D2D1::Ellipse({396,48},26,26),brush.Get());
            brush->SetColor(D2D1::ColorF(0x4C4389));
            dc->FillEllipse(D2D1::Ellipse({407,41},22,22),brush.Get());
        } else if (sky==Sky::Day) {
            brush->SetColor(D2D1::ColorF(0xFFF0BC));
            dc->FillEllipse(D2D1::Ellipse({394,49},29,29),brush.Get());
            brush->SetColor(D2D1::ColorF(0xFFFFFF,0.5f));
            for (int j=0; j<3; ++j)
                dc->FillEllipse(D2D1::Ellipse({435.f+j*17,38.f+j%2*4},21,4),brush.Get());
        } else {
        // Stripes cut into the sun towards the water.
        for (auto band : {D2D1::RectF(330, 28, 470, 66), D2D1::RectF(330, 68, 470, 78),
                          D2D1::RectF(330, 81, 470, 89), D2D1::RectF(330, 93, 470, 99),
                          D2D1::RectF(330, 104, 470, 109)}) {
            float k = (band.top - 28) / 80;
            brush->SetColor(D2D1::ColorF(1, 0.75f - k * 0.42f, 0.51f + k * 0.1f, 0.97f));
            dc->PushAxisAlignedClip(band, D2D1_ANTIALIAS_MODE_ALIASED);
            if (sky==Sky::Dawn) brush->SetColor(D2D1::ColorF(0xFFE0A6));
            if (sky==Sky::Dusk) brush->SetColor(D2D1::ColorF(0xFF779B));
            auto disc=sun;
            if (sky==Sky::Dusk) disc.point.y+=38;
            if (sky==Sky::Dawn) disc.point.y+=15;
            dc->FillEllipse(disc, brush.Get());
            dc->PopAxisAlignedClip();
        }
        }
        // Two layers of towers, including the stepped crown and beacon.
        dc->PushAxisAlignedClip({0, 0, 780, 115}, D2D1_ANTIALIAS_MODE_ALIASED);
        for (int i = 0; i < 29; ++i) {
            float x = 225.f + 11 * i, rise = static_cast<float>((i * 13 + 7) % 29);
            float a = std::clamp(std::min(x - 225, 540 - x) / 80, 0.f, 1.f);
            brush->SetColor(D2D1::ColorF(0x39234F, 0.62f * a));
            dc->FillRectangle({x, 106 - rise * a, x + 12, 118}, brush.Get());
        }
        for (auto b : {D2D1::RectF(278, 99, 314, 126), D2D1::RectF(308, 89, 324, 127),
                       D2D1::RectF(321, 110, 343, 126), D2D1::RectF(426, 96, 446, 125),
                       D2D1::RectF(442, 73, 459, 125), D2D1::RectF(445, 66, 456, 75),
                       D2D1::RectF(461, 84, 474, 127), D2D1::RectF(471, 106, 499, 125)}) {
            brush->SetColor(night);
            dc->FillRectangle(b, brush.Get());
            brush->SetColor(D2D1::ColorF(0xFFAB91, sky==Sky::Day ? 0.18f : 0.72f));
            for (float y = b.top + 4; y < 111; y += 9) dc->FillRectangle({b.left + 3, y, b.left + 7, y + 1.5f}, brush.Get());
        }
        brush->SetColor(night);
        dc->DrawLine({451, 55}, {451, 70}, brush.Get(), 1.6f);
        brush->SetColor(D2D1::ColorF(0xFF697F));
        dc->FillEllipse(D2D1::Ellipse({451, 55}, 1.8f, 1.8f), brush.Get());

        // Palm fronds follow quadratic arcs. Taper both the spine and the individual leaflets.
        auto palm = [&](float x, float y, float scale, float lean) {
            brush->SetColor(night);
            auto stem = [&](float t) { return D2D1::Point2F(x + lean * t * (2 - t), y + (132 - y) * t); };
            for (int j = 0; j < 20; ++j)
                dc->DrawLine(stem(j / 20.f), stem((j + 1.1f) / 20), brush.Get(), (4 + 0.24f * j) * scale);
            for (auto tip : {D2D1_POINT_2F{-55, 9}, {-37, -20}, {-27, 38}, {-10, 32},
                             {17, -23}, {47, -8}, {55, 19}, {30, 42}, {9, 33}}) {
                auto curve = [&](float t) {
                    return D2D1::Point2F(x + scale * (tip.x * t + wind*t*t*4), y + scale * (tip.y * t - 63 * t * (1 - t) + wind*t*tip.x*0.055f));
                };
                for (int j = 0; j < 17; ++j) {
                    const float t = j / 17.f;
                    auto p = curve(t);
                    dc->DrawLine(p, curve(t + 0.069f), brush.Get(), scale * (5 - 4 * t));
                    float drop = (1 - t) * (j % 3 == 0 ? 14 : 11);
                    dc->DrawLine(p, {p.x + tip.x * scale * 0.14f, p.y + scale * drop}, brush.Get(), scale * (3 - 2 * t));
                }
            }
        };
        palm(337, 48, 0.92f, 24);
        palm(483, 72, 0.55f, -13);
        dc->PopAxisAlignedClip();
        // A strip of water with reflected light.
        brush->SetColor(night);
        if (sky==Sky::Day) brush->SetColor(D2D1::ColorF(0x188F9E));
        if (sky==Sky::Dawn) brush->SetColor(D2D1::ColorF(0x6568A0));
        // Let the bay taper into the header at both shores and fade towards the tabs.
        for (int i = 0; i < 17; ++i) {
            const float edge = 0.3f * i * i;
            brush->SetOpacity(1.f - i / 17.f);
            dc->FillRectangle({272 + edge, 115.f + i, 507 - edge, 116.f + i}, brush.Get());
        }
        brush->SetOpacity(1);
        for (int i = 0; i < 4; ++i) {
            const float dx = i % 2 ? -4.f : 3.f, w = 36.f - i * 6;
            brush->SetColor(D2D1::ColorF(sky==Sky::Day || sky==Sky::Night ? 0xD4FFFC : 0xFF869D, 0.65f - 0.14f * i));
            dc->DrawLine({398 + dx - w, 116.f + 4 * i}, {398 + dx + w, 116.f + 4 * i}, brush.Get(), 1.6f);
        }
    });
}

bool bakeText(Gfx& g, const std::wstring& text, const Font& font, const Glow& glow, Sign& out, int kernAt,
              float kern) {
    out = Sign{};
    ComPtr<IDWriteTextLayout> layout = layoutText(g, text, font, kernAt, kern);
    if (!layout) return false;
    DWRITE_TEXT_METRICS m{};
    layout->GetMetrics(&m);
    out.width = textWidth(layout.Get(), font);
    out.height = m.height;
    out.pad = std::ceil(180 * glow.s);
    // Script fonts reach past their box: leave room for that in the mask too.
    const float over = font.size * 0.35f;
    const float bw = m.widthIncludingTrailingWhitespace + 2 * out.pad + 2 * over;
    const float bh = m.height + 2 * out.pad + 2 * over;

    Saved saved(g.dc);
    ComPtr<ID2D1SolidColorBrush> white;
    g.dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &white);
    g.dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    ComPtr<ID2D1Bitmap1> mask = drawInto(g.dc, bw, bh, [&] {
        g.dc->DrawTextLayout(D2D1::Point2F(out.pad + over, out.pad + over), layout.Get(), white.Get(),
                             D2D1_DRAW_TEXT_OPTIONS_NONE);
    });
    if (!mask || !bake(g, mask.Get(), bw, bh, glow, out)) return false;
    out.pad += over;
    return true;
}

bool bakeShape(Gfx& g, float w, float h, const std::function<void(ID2D1DeviceContext*, ID2D1Brush*)>& draw,
               const Glow& glow, Sign& out) {
    out = Sign{};
    out.width = w;
    out.height = h;
    out.pad = std::ceil(180 * glow.s);
    const float bw = w + 2 * out.pad, bh = h + 2 * out.pad;
    Saved saved(g.dc);
    ComPtr<ID2D1SolidColorBrush> white;
    g.dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &white);
    ComPtr<ID2D1Bitmap1> mask = drawInto(g.dc, bw, bh, [&] {
        g.dc->SetTransform(D2D1::Matrix3x2F::Translation(out.pad, out.pad));
        draw(g.dc, white.Get());
        g.dc->SetTransform(D2D1::Matrix3x2F::Identity());
    });
    return mask && bake(g, mask.Get(), bw, bh, glow, out);
}

bool bakeBeam(Gfx& g, float w, float h, float sigma, Rgb color, float opacity, Sign& out) {
    out = Sign{};
    out.width = w;
    out.height = h;
    out.pad = std::ceil(3 * sigma);
    const float bw = w + 2 * out.pad, bh = h + 2 * out.pad;
    Saved saved(g.dc);
    ComPtr<ID2D1SolidColorBrush> white;
    g.dc->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &white);
    ComPtr<ID2D1Bitmap1> mask = drawInto(g.dc, bw, bh, [&] {
        g.dc->FillRectangle(D2D1::RectF(out.pad, out.pad, out.pad + w, out.pad + h), white.Get());
    });
    if (!mask) return false;
    out.lit = newTarget(g.dc, bw, bh);
    if (!out.lit) return false;
    g.dc->SetTarget(out.lit.Get());
    g.dc->Clear(D2D1::ColorF(0, 0, 0, 0));
    if (auto e = tinted(g.dc, mask.Get(), color, opacity, sigma)) g.dc->DrawImage(e.Get());
    return true;
}

}  // namespace luz::ui
