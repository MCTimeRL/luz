#include "ui/kit.h"

#include <algorithm>
#include <cmath>

using Microsoft::WRL::ComPtr;

namespace luz::ui {

IDWriteTextLayout* Kit::layout(Gfx& g, const std::wstring& s, const Font& f) {
    wchar_t k[160];
    swprintf_s(k, L"\x1F%s/%d/%d/%.2f/%.2f/%.2f/%d", f.family, f.weight, f.stretch, f.size, f.spacing, f.maxWidth,
               f.wrap ? 1 : 0);
    std::wstring key = s + k;
    auto it = layouts_.find(key);
    if (it != layouts_.end()) return it->second.Get();
    if (layouts_.size() > 800) layouts_.clear();
    ComPtr<IDWriteTextLayout> l = layoutText(g, s, f);
    IDWriteTextLayout* raw = l.Get();
    layouts_[key] = std::move(l);
    return raw;
}

D2D1_SIZE_F Kit::size(Gfx& g, const std::wstring& s, const Font& f) {
    IDWriteTextLayout* l = layout(g, s, f);
    DWRITE_TEXT_METRICS m{};
    if (!l || FAILED(l->GetMetrics(&m))) return {0, 0};
    return {std::max(0.f, m.widthIncludingTrailingWhitespace - f.spacing), m.height};
}

ID2D1SolidColorBrush* Kit::solid(D2D1_COLOR_F c) {
    brush_->SetColor(c);
    return brush_.Get();
}

void Kit::text(Gfx& g, const std::wstring& s, const Font& f, float x, float y, D2D1_COLOR_F c, int align) {
    if (s.empty() || c.a <= 0.003f) return;
    IDWriteTextLayout* l = layout(g, s, f);
    if (!l) return;
    if (align) {
        float w = size(g, s, f).width;
        x -= align == 2 ? w : w / 2;
    }
    g.dc->DrawTextLayout(D2D1::Point2F(x, y), l, solid(c), D2D1_DRAW_TEXT_OPTIONS_NONE);
}

void Kit::textMid(Gfx& g, const std::wstring& s, const Font& f, float x, float cy, D2D1_COLOR_F c, int align) {
    text(g, s, f, x, cy - size(g, s, f).height / 2, c, align);
}

void Kit::drop() {
    s_ = shadowH_ = 0;
    logo_ = shadow_ = switchGlow_ = Sign{};
    for (auto& c : chipGlow_) c = Sign{};
    brush_.Reset();
    card_.Reset();
    highlight_.Reset();
    underline_.Reset();
    fadeTop_.Reset();
    fadeBottom_.Reset();
    glow_.Reset();
    layouts_.clear();
}

void Kit::prepare(Gfx& g, float h) {
    const float s = h / 1440.f;
    const float cardH = h - 2 * kMargin * s;
    if (std::fabs(s - s_) < 0.0005f && brush_ && std::fabs(cardH - shadowH_) < 1) return;
    drop();
    s_ = s;
    shadowH_ = cardH;
    ID2D1DeviceContext* dc = g.dc;
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    dc->CreateSolidColorBrush(white(), &brush_);

    auto linear = [&](std::initializer_list<D2D1_GRADIENT_STOP> stops, ComPtr<ID2D1LinearGradientBrush>& out) {
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops.begin(), static_cast<UINT32>(stops.size()), &c);
        dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, 0}, {1, 0}), c.Get(), &out);
    };
    // The card: night blue, a little lighter at the top.
    linear({{0, rgba(44, 39, 72, 0.95f)}, {1, rgba(26, 23, 44, 0.965f)}}, card_);
    // The chosen row: white that fades towards the right.
    linear({{0, white(1)}, {0.55f, white(0.97f)}, {1, white(0.66f)}}, highlight_);
    linear({{0, rgba(kPink.r, kPink.g, kPink.b, 1)}, {0.6f, rgba(kPink.r, kPink.g, kPink.b, 0.35f)},
            {1, rgba(kPink.r, kPink.g, kPink.b, 0)}},
           underline_);
    // Where the list runs on past its edges, it fades into the card.
    linear({{0, rgba(40, 35, 65, 0.97f)}, {1, rgba(40, 35, 65, 0)}}, fadeTop_);
    linear({{0, rgba(29, 26, 48, 0)}, {1, rgba(29, 26, 48, 0.97f)}}, fadeBottom_);
    {
        // The neon sign's light on the card, from the top left.
        D2D1_GRADIENT_STOP stops[] = {{0, rgba(kPink.r, kPink.g, kPink.b, 0.20f)},
                                      {0.5f, rgba(kPink.r, kPink.g, kPink.b, 0.06f)},
                                      {1, rgba(kPink.r, kPink.g, kPink.b, 0)}};
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops, 3, &c);
        dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1), c.Get(), &glow_);
    }

    Font logo = font(L"Segoe Script", 92 * s, DWRITE_FONT_WEIGHT_BOLD);
    bakeText(g, L"luz", logo, Glow{kPink, 0.9f, s}, logo_, 1, -14 * s);
    bakeBeam(g, kCardW * s, cardH, 36 * s, Rgb{0, 0, 0}, 0.55f, shadow_);
    for (int i = 0; i < 5; i++) bakeBeam(g, 46 * s, 46 * s, 11 * s, kPalette[i], 0.95f, chipGlow_[i]);
    bakeBeam(g, 64 * s, 36 * s, 9 * s, kPink, 0.75f, switchGlow_);
}

// ---- The card ---------------------------------------------------------------------------------------------------

Card Kit::beginCard(Gfx& g, float w, float h, float amount, double since) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float e = easeOut(amount);
    Card c;
    c.s = s;
    c.since = since;
    c.x = w - (kMargin + kCardW) * s + (1 - e) * 70 * s;
    c.y = kMargin * s;
    c.r = c.x + kCardW * s;
    c.b = h - kMargin * s;
    c.x0 = c.x + kPad * s;
    c.x1 = c.r - kPad * s;

    dc->GetTransform(&base_);
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), e),
                  nullptr);

    shadow_.draw(dc, c.x, c.y + 18 * s, 1, 0);
    const D2D1_ROUNDED_RECT card = D2D1::RoundedRect(D2D1::RectF(c.x, c.y, c.r, c.b), kRadius * s, kRadius * s);
    card_->SetStartPoint({0, c.y});
    card_->SetEndPoint({0, c.b});
    dc->FillRoundedRectangle(card, card_.Get());
    glow_->SetCenter({c.x + 150 * s, c.y + 70 * s});
    glow_->SetRadiusX(560 * s);
    glow_->SetRadiusY(420 * s);
    dc->FillRoundedRectangle(card, glow_.Get());
    dc->DrawRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(c.x + 0.75f * s, c.y + 0.75f * s, c.r - 0.75f * s, c.b - 0.75f * s),
                          kRadius * s, kRadius * s),
        solid(white(0.08f)), 1.5f * s);

    logo_.draw(dc, c.x + 28 * s, c.y + 6 * s, ignite(since - 0.08), 1);
    return c;
}

void Kit::endCard(Gfx& g) { g.dc->PopLayer(); }

void Kit::beginPage(Gfx& g, const Card& c, double age, int dir) {
    const float pe = easeOut(clamp01(age / 0.24));
    g.dc->SetTransform(D2D1::Matrix3x2F::Translation((1 - pe) * 40 * c.s * dir, 0) * base_);
    g.dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                           D2D1::IdentityMatrix(), pe),
                    nullptr);
}

void Kit::endPage(Gfx& g) {
    g.dc->PopLayer();
    g.dc->SetTransform(base_);
}

void Kit::tabs(Gfx& g, const Card& c, const std::vector<std::wstring>& names, int active, double t) {
    const float s = c.s, titleCy = c.y + kTitleY * s;
    float tx = c.x0;
    for (int i = 0; i < static_cast<int>(names.size()); i++) {
        const std::wstring& n = names[i];
        const Font f = heading(34, s);
        const float tw = size(g, n, f).width;
        textMid(g, n, f, tx, titleCy, i == active ? white() : white(0.32f));
        if (i == active) {
            underline_->SetStartPoint({tx, 0});
            underline_->SetEndPoint({tx + tw * 1.6f, 0});
            g.dc->FillRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(tx, titleCy + 22 * s, tx + tw, titleCy + 25.5f * s), 2 * s, 2 * s),
                underline_.Get());
        }
        tx += tw + 30 * s;
    }
    const float cw = chip(g, L"9", c.x1, titleCy, kChipCard, t);
    chip(g, L"7", c.x1 - cw - 8 * s, titleCy, kChipCard, t);
}

void Kit::backTitle(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& right) {
    const float s = c.s, titleCy = c.y + kTitleY * s;
    ID2D1SolidColorBrush* b = solid(white(0.6f));
    const float cx = c.x0 + 5 * s;
    g.dc->DrawLine({cx + 7 * s, titleCy - 11 * s}, {cx, titleCy}, b, 3 * s);
    g.dc->DrawLine({cx, titleCy}, {cx + 7 * s, titleCy + 11 * s}, b, 3 * s);
    textMid(g, title, heading(34, s), c.x0 + 28 * s, titleCy, white());
    if (!right.empty()) textMid(g, right, font(kUi, 20 * s), c.x1, titleCy, white(0.45f), 2);
}

// ---- The list ---------------------------------------------------------------------------------------------------

void Kit::scrollTo(ListMotion& m, float selY, float selH, float above, float total, float view, double dt) {
    const float s = s_;
    float want = 0;
    if (selY >= 0 && total > view) {
        // Keep the chosen row in view, with the header above it when it is the first of a section.
        want = std::clamp(m.scroll, selY + selH + 0.6f * kSetRowH * s - view, selY - above - 0.6f * kSetRowH * s);
        want = std::clamp(want, 0.f, total - view);
    }
    m.scroll = approach(m.scroll, want, dt, 16);
}

void Kit::beginList(Gfx& g, const Card& c, ListMotion& m, float ty, float th, double dt) {
    const float s = c.s;
    ID2D1DeviceContext* dc = g.dc;
    dc->PushAxisAlignedClip(D2D1::RectF(c.x, listTop(c) - 4 * s, c.r, listBottom(c)), D2D1_ANTIALIAS_MODE_ALIASED);
    if (th <= 0) return;
    if (m.hlY < 0) m.hlY = ty, m.hlH = th;
    m.hlY = approach(m.hlY, ty, dt, 22);
    m.hlH = approach(m.hlH, th, dt, 22);
    highlight_->SetStartPoint({c.x + 18 * s, 0});
    highlight_->SetEndPoint({c.r - 18 * s, 0});
    dc->FillRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(c.x + 18 * s, m.hlY + 3 * s, c.r - 18 * s, m.hlY + m.hlH - 3 * s), 13 * s,
                          13 * s),
        highlight_.Get());
}

void Kit::endList(Gfx& g, const Card& c, const ListMotion& m, float total) {
    const float s = c.s, top = listTop(c), bottom = listBottom(c), view = bottom - top;
    ID2D1DeviceContext* dc = g.dc;
    if (m.scroll > 1) {
        fadeTop_->SetStartPoint({0, top - 4 * s});
        fadeTop_->SetEndPoint({0, top + 34 * s});
        dc->FillRectangle(D2D1::RectF(c.x + 1, top - 4 * s, c.r - 1, top + 34 * s), fadeTop_.Get());
    }
    if (total - m.scroll > view + 1) {
        fadeBottom_->SetStartPoint({0, bottom - 48 * s});
        fadeBottom_->SetEndPoint({0, bottom});
        dc->FillRectangle(D2D1::RectF(c.x + 1, bottom - 48 * s, c.r - 1, bottom), fadeBottom_.Get());
    }
    dc->PopAxisAlignedClip();
}

// ---- Rows -------------------------------------------------------------------------------------------------------

void Kit::toggle(Gfx& g, float right, float cy, float knob, bool onLight) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float w = 64 * s, h = 36 * s, x = right - w, y = cy - h / 2;
    switchGlow_.draw(dc, x, y, knob * (onLight ? 0.55f : 0.9f), 0);
    const D2D1_ROUNDED_RECT track = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), h / 2, h / 2);
    dc->FillRoundedRectangle(track, solid(onLight ? ink(0.16f) : white(0.16f)));
    if (knob > 0.003f) dc->FillRoundedRectangle(track, solid(rgba(kPink.r, kPink.g, kPink.b, knob)));
    const float r = 14 * s, kx = x + h / 2 + knob * (w - h);
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy + 1.5f * s), r + 0.5f * s, r + 0.5f * s),
                    solid(D2D1::ColorF(0, 0, 0, 0.22f)));
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy), r, r), solid(white()));
}

float Kit::chip(Gfx& g, const std::wstring& label, float right, float cy, int style, double t) {
    const float s = s_;
    const Font f = font(L"Bahnschrift", 19 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0.5f * s);
    const float tw = size(g, label, f).width;
    const float h = (style == 3 ? 34 : 40) * s, w = std::max(h, tw + 2 * (style == 3 ? 10 : 14) * s);
    const D2D1_ROUNDED_RECT r = D2D1::RoundedRect(D2D1::RectF(right - w, cy - h / 2, right, cy + h / 2), 8 * s, 8 * s);
    D2D1_COLOR_F fill, line, txt;
    switch (style) {
    case 1: fill = ink(0.06f); line = ink(0.25f); txt = ink(); break;
    case 2: {
        float pulse = 0.75f + 0.25f * static_cast<float>(std::sin(t * 6));
        fill = rgba(kPink.r, kPink.g, kPink.b, pulse);
        line = rgba(255, 160, 210, 1);
        txt = white();
        break;
    }
    case 3: fill = white(); line = white(0); txt = ink(); break;
    case 4: fill = amber(0.16f); line = amber(0.9f); txt = amber(); break;
    case 5: fill = rgba(255, 170, 60, 0.22f); line = rgba(205, 120, 0); txt = rgba(150, 82, 0); break;
    default: fill = white(0.10f); line = white(0.28f); txt = white(); break;
    }
    g.dc->FillRoundedRectangle(r, solid(fill));
    if (line.a > 0) g.dc->DrawRoundedRectangle(r, solid(line), std::max(1.f, 1.2f * s));
    textMid(g, label, f, right - w / 2, cy, txt, 1);
    return w;
}

float Kit::letterChip(Gfx& g, float cx, float cy, int color, float k, bool hl, const std::wstring& letter, float lit) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const Font letterF = font(L"Bahnschrift", 24 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    const float cs = 46 * s, ctop = cy - cs / 2;
    const Rgb c = kPalette[color];
    chipGlow_[color].draw(dc, cx, ctop, k * (hl ? 0.6f : 1.f) * lit, 0);
    const D2D1_COLOR_F chipC = rgba(c.r * k + 88 * (1 - k), c.g * k + 82 * (1 - k), c.b * k + 118 * (1 - k));
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx, ctop, cx + cs, ctop + cs), 13 * s, 13 * s),
                             solid(chipC));
    textMid(g, letter, letterF, cx + cs / 2, cy, white(0.95f), 1);
    return cs;
}

void Kit::choice(Gfx& g, float x1, float cy, D2D1_COLOR_F fg, D2D1_COLOR_F dim, const std::wstring& count,
                 const std::wstring& value, bool known) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    ID2D1SolidColorBrush* b = solid(withA(fg, 0.8f));
    const float ar = x1 - 4 * s, al = x1 - 40 * s;
    dc->DrawLine({ar - 7 * s, cy - 10 * s}, {ar, cy}, b, 2.5f * s);
    dc->DrawLine({ar, cy}, {ar - 7 * s, cy + 10 * s}, b, 2.5f * s);
    dc->DrawLine({al, cy - 10 * s}, {al - 7 * s, cy}, b, 2.5f * s);
    dc->DrawLine({al - 7 * s, cy}, {al, cy + 10 * s}, b, 2.5f * s);
    const float countR = x1 - 64 * s;
    const Font smallF = font(kUi, 22 * s);
    textMid(g, known ? count : L"?", smallF, countR, cy, dim, 2);
    const float vw = size(g, count, smallF).width;
    textMid(g, value, font(kUi, 25 * s), countR - vw - 18 * s, cy, fg, 2);
}

float Kit::slider(Gfx& g, float x1, float cy, float shown, bool hl, const std::wstring& label, D2D1_COLOR_F fg,
                  float mark) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float tr_ = x1 - 104 * s, tw = 210 * s, tl = tr_ - tw, th = 6 * s;
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, tr_, cy + th / 2), th / 2, th / 2),
                             solid(hl ? ink(0.15f) : white(0.2f)));
    const float fx = tl + tw * shown;
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, fx, cy + th / 2), th / 2, th / 2),
                             solid(rgba(kPink.r, kPink.g, kPink.b)));
    if (mark >= 0) {
        const float mx = tl + tw * std::min(1.f, mark);
        dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(mx - 1.25f * s, cy - 11 * s, mx + 1.25f * s, cy + 11 * s),
                                                   1.25f * s, 1.25f * s),
                                 solid(hl ? ink(0.45f) : white(0.55f)));
    }
    const float kr = 12 * s;
    dc->FillEllipse(D2D1::Ellipse({fx, cy + 1.5f * s}, kr + 0.5f * s, kr + 0.5f * s), solid(D2D1::ColorF(0, 0, 0, 0.22f)));
    dc->FillEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(white()));
    if (hl) dc->DrawEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(ink(0.18f)), std::max(1.f, s));
    textMid(g, label, font(kUi, 25 * s), x1, cy, fg, 2);
    return tl;
}

void Kit::separator(Gfx& g, float x0, float x1, float y) {
    g.dc->DrawLine({x0, y}, {x1, y}, solid(white(0.07f)), std::max(1.f, s_));
}

void Kit::chevron(Gfx& g, float x, float cy, D2D1_COLOR_F c) {
    const float s = s_;
    ID2D1SolidColorBrush* b = solid(c);
    g.dc->DrawLine({x, cy - 8 * s}, {x + 7 * s, cy}, b, 2.5f * s);
    g.dc->DrawLine({x + 7 * s, cy}, {x, cy + 8 * s}, b, 2.5f * s);
}

// ---- Detail, footer, toast --------------------------------------------------------------------------------------

void Kit::detail(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& meta, const std::wstring& body,
                 const std::wstring& status, D2D1_COLOR_F statusC) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = c.s, x0 = c.x0, x1 = c.x1, dy = listBottom(c);
    dc->DrawLine({x0, dy}, {x1, dy}, solid(white(0.08f)), std::max(1.f, s));
    if (title.empty()) return;
    text(g, title, heading(28, s), x0, dy + 24 * s, white());
    underline_->SetStartPoint({x0, 0});
    underline_->SetEndPoint({x1, 0});
    dc->FillRectangle(D2D1::RectF(x0, dy + 66 * s, x1, dy + 68 * s), underline_.Get());
    text(g, meta, font(kUi, 19 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0), x0, dy + 80 * s,
         white(0.45f));
    dc->PushAxisAlignedClip(D2D1::RectF(x0, dy + 110 * s, x1, dy + kDetailH * s - 44 * s), D2D1_ANTIALIAS_MODE_ALIASED);
    text(g, body, font(kUi, 23 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0, true), x0,
         dy + 110 * s, white(0.8f));
    dc->PopAxisAlignedClip();
    text(g, status, font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0), x0,
         dy + kDetailH * s - 40 * s, statusC);
}

void Kit::footer(Gfx& g, const Card& c, const std::vector<Hint>& hints, const std::wstring& always, double t) {
    const float s = c.s;
    const Font hintF = heading(25, s);
    const float fy = c.b - kFootH * s / 2;
    float hx = c.x1;
    for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
        float cw = chip(g, it->key, hx, fy, kChipWhite, t);
        float lw = size(g, it->what, hintF).width;
        textMid(g, it->what, hintF, hx - cw - 10 * s, fy, white(), 2);
        hx -= cw + 10 * s + lw + 28 * s;
    }
    // Left out when the hints need the room.
    const Font alwaysF = font(kUi, 19 * s);
    if (c.x0 + size(g, always, alwaysF).width + 16 * s < hx) textMid(g, always, alwaysF, c.x0, fy, white(0.4f));
}

void Kit::toast(Gfx& g, float w, double age, const std::wstring& title, const std::wstring& sub, float hide) {
    if (age < 0 || age > 3.2 || title.empty()) return;
    const float a = clamp01(age / 0.2) * clamp01((3.2 - age) / 0.5) * (1 - hide);
    if (a <= 0.003f) return;
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const Font titleF = heading(26, s), subF = font(kUi, 20 * s);
    const float tw = std::max(size(g, title, titleF).width, size(g, sub, subF).width);
    const float bw = tw + 96 * s, bh = sub.empty() ? 68 * s : 92 * s;
    const float x = w - kMargin * s - bw + (1 - easeOut(clamp01(age / 0.3))) * 40 * s, y = kMargin * s;
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), a),
                  nullptr);
    const D2D1_ROUNDED_RECT box = D2D1::RoundedRect(D2D1::RectF(x, y, x + bw, y + bh), 20 * s, 20 * s);
    card_->SetStartPoint({0, y});
    card_->SetEndPoint({0, y + bh});
    dc->FillRoundedRectangle(box, card_.Get());
    dc->DrawRoundedRectangle(box, solid(white(0.10f)), 1.5f * s);
    // Luz's light: a pink dot that glows.
    const float dx = x + 34 * s, dy = y + bh / 2;
    chipGlow_[0].draw(dc, dx - 23 * s, dy - 23 * s, 0.8f, 0);
    dc->FillEllipse(D2D1::Ellipse({dx, dy}, 7 * s, 7 * s), solid(rgba(kPink.r, kPink.g, kPink.b)));
    if (sub.empty()) {
        textMid(g, title, titleF, x + 62 * s, dy, white());
    } else {
        textMid(g, title, titleF, x + 62 * s, y + 32 * s, white());
        textMid(g, sub, subF, x + 62 * s, y + 63 * s, white(0.7f));
    }
    dc->PopLayer();
}

}  // namespace luz::ui
