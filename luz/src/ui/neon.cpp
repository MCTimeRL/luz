#include "ui/neon.h"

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
    if (font.maxWidth > 0 && !font.wrap) {
        ComPtr<IDWriteInlineObject> ellipsis;
        g.dw->CreateEllipsisTrimmingSign(fmt.Get(), &ellipsis);
        DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        fmt->SetTrimming(&trim, ellipsis.Get());
    }
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(g.dw->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), fmt.Get(), maxW,
                                      font.wrap ? font.size * 40 : font.size * 2, &layout)))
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
