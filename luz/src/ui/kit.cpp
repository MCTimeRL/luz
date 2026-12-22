#include "ui/kit.h"

#include "ui/wordmark.h"

#include <algorithm>
#include <cmath>

using Microsoft::WRL::ComPtr;

namespace luz::ui {

namespace {
Translator g_translator = nullptr;
}

void setTranslator(Translator fn) { g_translator = fn; }

IDWriteTextLayout* Kit::layout(Gfx& g, const std::wstring& s, const Font& f) {
    const wchar_t* tr = g_translator ? g_translator(s.c_str()) : nullptr;
    std::wstring translated;
    const std::wstring* p = &s;
    if (tr) {
        translated = tr;
        p = &translated;
    }
    const std::wstring& text = *p;
    wchar_t k[160];
    swprintf_s(k, L"\x1F%s/%d/%d/%.2f/%.2f/%.2f/%.2f/%d", f.family, f.weight, f.stretch, f.size, f.spacing, f.maxWidth,
               f.maxHeight, f.wrap ? 1 : 0);
    std::wstring key = text + k;
    auto it = layouts_.find(key);
    if (it != layouts_.end()) return it->second.Get();
    if (layouts_.size() > 800) layouts_.clear();
    ComPtr<IDWriteTextLayout> l = layoutText(g, text, f);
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
    logo_ = logoSparks_ = shadow_ = switchGlow_ = Sign{};
    for (auto& c : chipGlow_) c = Sign{};
    horizon_.Reset();
    for (auto& m : mini_) m.Reset();
    for (auto& frame : wind_) frame.Reset();
    clearLogos();
    brush_.Reset();
    card_.Reset();
    highlight_.Reset();
    underline_.Reset();
    fadeTop_.Reset();
    fadeBottom_.Reset();
    glow_.Reset();
    layouts_.clear();
}

ID2D1Bitmap1* Kit::miniature(Gfx& g, Sky sky) {
    auto& frame = mini_[static_cast<int>(sky)];
    if (!frame) frame = bakeHorizon(g,.6f,sky);
    return frame.Get();
}

void Kit::prepare(Gfx& g, float h) {
    const float s = h / 1440.f;
    const float cardH = h - 2 * kMargin * s;
    const bool fresh = std::fabs(s-s_)>=0.0005f || !brush_ || std::fabs(cardH-shadowH_)>=1;
    const Sky next = look.sky();
    if (!fresh && next==sky_ && alpha_==look.transparency) return;
    if (fresh) drop();
    if (fresh || next!=sky_) {
        sky_ = next;
        for (auto& frame : wind_) frame.Reset();
        horizon_=bakeHorizon(g,s,sky_);
    }
    alpha_=look.transparency;
    card_.Reset();
    glow_.Reset();
    s_ = s;
    shadowH_ = cardH;
    ID2D1DeviceContext* dc = g.dc;
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    if (fresh) dc->CreateSolidColorBrush(white(), &brush_);

    auto linear = [&](std::initializer_list<D2D1_GRADIENT_STOP> stops, ComPtr<ID2D1LinearGradientBrush>& out) {
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops.begin(), static_cast<UINT32>(stops.size()), &c);
        dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, 0}, {1, 0}), c.Get(), &out);
    };
    // The horizon ends just above the tabs. Leave more of the game visible through the list.
    struct SkyPaint { Rgb high, low, core, halo; };
    static constexpr SkyPaint skies[] = {
        {{54,59,107},{111,63,101},{255,202,162},{244,150,177}},
        {{20,66,103},{17,84,108},{111,232,241},{78,184,229}},
        {{52,31,81},{74,35,83},{255,144,91},{255,90,130}},
        {{40,26,86},{83,32,93},{255,102,128},{157,72,194}},
        {{12,16,53},{28,23,71},{85,86,151},{64,51,140}}
    };
    const auto& paint = skies[static_cast<int>(sky_)];
    const float a=alpha_/100.f;
    linear({{0,rgba(paint.high,1-0.3f*a)}, {0.073f,rgba(paint.low,1-0.35f*a)},
            {0.099f,rgba(23,20,44,1-0.2f*a)}, {0.17f,rgba(19,17,40,1-0.8f*a)},
            {0.74f,rgba(16,16,35,1-0.9f*a)}, {1,rgba(20,17,38,1-0.35f*a)}},card_);
    {
        D2D1_GRADIENT_STOP stops[] = {{0, rgba(paint.core, 0.93f)}, {0.42f, rgba(paint.halo, 0.72f)},
                                      {1, rgba(188, 64, 183, 0)}};
        ComPtr<ID2D1GradientStopCollection> c;
        dc->CreateGradientStopCollection(stops, 3, &c);
        dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1), c.Get(), &glow_);
    }
    if (!fresh) return;
    linear({{0, rgba(255, 243, 248)}, {0.55f, rgba(255, 250, 244, 0.98f)}, {1, rgba(255, 211, 227, 0.95f)}}, highlight_);
    linear({{0, rgba(kPink)}, {0.57f, rgba(255, 132, 145)}, {1, rgba(255, 205, 132)}}, underline_);
    linear({{0, rgba(19, 17, 40)}, {1, rgba(19, 17, 40, 0)}}, fadeTop_);
    linear({{0, rgba(16, 16, 35, 0)}, {1, rgba(16, 16, 35)}}, fadeBottom_);
    bakeWordmark(g, 150 * s, s, logo_, logoSparks_);
    bakeBeam(g, kCardW * s, cardH, 36 * s, Rgb{0, 0, 0}, 0.22f, shadow_);
    for (int i = 0; i < 5; i++) bakeBeam(g, 46 * s, 46 * s, 11 * s, kPalette[i], 0.95f, chipGlow_[i]);
    bakeBeam(g, 64 * s, 36 * s, 9 * s, kPink, 0.75f, switchGlow_);
}

void Kit::drawLogo(ID2D1DeviceContext* dc, float x, float y, float bright) const {
    const float down = 23 * s_;  // the wordmark's baseline where the script "luz" had its own
    logo_.draw(dc, x, y + down, bright, 1);
    logoSparks_.draw(dc, x, y + down, bright, 0);
}

// ---- The card ---------------------------------------------------------------------------------------------------

Card Kit::beginCard(Gfx& g, float w, float h, float amount, double since, const std::wstring& label) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float e = easeOut(amount);
    const bool motion=look.motion();
    const float time=motion ? static_cast<float>(since) : 0.f;
    const int wind=std::clamp(static_cast<int>(std::round(4*std::sin(time*1.35f)))+4,0,8);
    if (wind!=4 && !wind_[wind]) wind_[wind]=bakeHorizon(g,s,sky_,(wind-4)*0.25f);
    Card c;
    c.s = s;
    c.since = since;
    c.x = w - (kMargin + kCardW) * s + (motion ? (1-e)*70*s : 0);
    c.y = kMargin * s;
    c.r = c.x + kCardW * s;
    c.b = h - kMargin * s;
    c.x0 = c.x + kPad * s;
    c.x1 = c.r - kPad * s;
    g.glass = {c.x,c.y,c.r-c.x,c.b-c.y,kRadius*s,e*look.blur/100};

    dc->GetTransform(&base_);
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), e),
                  nullptr);

    shadow_.draw(dc, c.x, c.y + 18 * s, 1, 0);
    const D2D1_ROUNDED_RECT card = D2D1::RoundedRect(D2D1::RectF(c.x, c.y, c.r, c.b), kRadius * s, kRadius * s);
    card_->SetStartPoint({0, c.y});
    card_->SetEndPoint({0, c.b});
    dc->FillRoundedRectangle(card, card_.Get());
    glow_->SetCenter({c.x + 396 * s, c.y + 92 * s});
    glow_->SetRadiusX(294 * s);
    glow_->SetRadiusY(136 * s);
    dc->PushAxisAlignedClip({c.x, c.y, c.r, c.y + 132 * s}, D2D1_ANTIALIAS_MODE_ALIASED);
    dc->FillRoundedRectangle(card, glow_.Get());
    auto* frame = wind_[wind] ? wind_[wind].Get() : horizon_.Get();
    if (frame) dc->DrawBitmap(frame, D2D1::RectF(c.x, c.y, c.r, c.y + 132*s));
    for (int i=0; i<3; ++i) {
        const float x=c.x+(368+15*i+9*std::sin(2.4f*time+2*i))*s, y=c.y+(117+4*i)*s;
        dc->DrawLine({x,y},{x+14*s,y},solid(white(0.35f+0.2f*std::sin(time*3+i))),1.4f*s);
    }
    if (sky_==Sky::Dusk || sky_==Sky::Night) {
        for (int i=0; i<8; ++i) {
            const float x=c.x+(i%2 ? 452 : 464)*s, y=c.y+(87+6*(i/2))*s;
            dc->FillRectangle({x,y,x+3*s,y+2*s},solid(amber(clamp01(0.45+std::sin(time*0.65+i*8)))));
        }
    }
    float flight=std::fmod(time+2,38.f);
    if (motion && flight>6 && flight<14) {
        const float k=(flight-6)/8, x=c.x+(265+268*k)*s, y=c.y+(39-24*k)*s;
        auto* b=solid(white(0.85f*clamp01(10*k)*clamp01(10-10*k)));
        dc->DrawLine({x-9*s,y},{x+7*s,y},b,2*s);
        dc->DrawLine({x-5*s,y-6*s},{x+2*s,y},b,2*s);
        dc->DrawLine({x-4*s,y+5*s},{x+2*s,y},b,2*s);
    }
    dc->PopAxisAlignedClip();
    dc->DrawRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(c.x + 0.75f * s, c.y + 0.75f * s, c.r - 0.75f * s, c.b - 0.75f * s),
                          kRadius * s, kRadius * s),
        solid(white(0.2f)), 1.5f * s);

    const float lit = (motion ? ignite(since-0.08) : 1) * (std::min(1.f,0.43f+0.008f*look.neon)) *
                      (0.96f+0.04f*std::cos(time*2.1f));
    drawLogo(dc,c.x+30*s,c.y+2*s,lit);
    auto brand = font(L"Bahnschrift", 22 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 3 * s);
    textMid(g, label, brand, c.x + 184 * s, c.y + 77 * s, rgba(255, 224, 232));
    return c;
}

void Kit::endCard(Gfx& g) { g.dc->PopLayer(); }

void Kit::beginPage(Gfx& g, const Card& c, double age, int dir) {
    const float pe = look.motion() ? easeOut(clamp01(age / 0.24)) : 1;
    g.dc->SetTransform(D2D1::Matrix3x2F::Translation((1 - pe) * 40 * c.s * dir, 0) * base_);
    g.dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                           D2D1::IdentityMatrix(), pe),
                    nullptr);
}

void Kit::endPage(Gfx& g) {
    g.dc->PopLayer();
    g.dc->SetTransform(base_);
}

void Kit::tabs(Gfx& g, const Card& c, const std::vector<TabLabel>& tabs, int active, double t) {
    const float s = c.s, cy = c.y + kTitleY * s;
    const Font nameF = heading(tabs.size() >= 6 ? 23.f : tabs.size() == 5 ? 26.f : tabs.size()>3 ? 28.f : 32.f, s);
    const float cw = chip(g, L"9", c.x1, cy, kChipCard, t);
    const float keys = cw + 8 * s + chip(g, L"7", c.x1 - cw - 8 * s, cy, kChipCard, t);
    const float room = c.x1 - c.x0 - keys - (tabs.size()>=6 ? 14 : 24) * s;
    const float inset = (tabs.size()>=6 ? 29 : 36) * s;
    struct Position { float x, w; };
    std::vector<Position> pos;
    float x = 0;
    for (const auto& tab : tabs) {
        float width = tabs.size()>=7 && int(pos.size())!=active ? 58*s : size(g, tab.name, nameF).width + inset;
        pos.push_back({x, width});
        x += width + (tabs.size() >= 6 ? 10 : tabs.size() == 5 ? 14 : tabs.size()>3 ? 20 : 32) * s;
    }
    tabHits_.clear();
    auto a = pos[active];
    tabScroll_ = std::clamp(tabScroll_, std::min(a.x, a.x + a.w - room), a.x);
    g.dc->PushAxisAlignedClip({c.x0 - 2 * s, cy - 34 * s, c.x0 + room, cy + 40 * s}, D2D1_ANTIALIAS_MODE_ALIASED);
    for (int i = 0; i < static_cast<int>(tabs.size()); ++i) {
        const float tx = c.x0 + pos[i].x - tabScroll_;
        tabHits_.push_back({std::max(c.x0, tx-6*s), cy-32*s,
                            std::min(c.x0+room, tx+pos[i].w+6*s), cy+32*s});
        const bool on = i == active;
        icon(g, tabs[i].icon, tx + inset*.36f, cy, inset*.72f, on ? accent(false) : muted());
        if (tabs.size()<7 || on) textMid(g, tabs[i].name, nameF, tx + inset, cy, on ? white() : muted());
        if (on) {
            underline_->SetStartPoint({tx, 0});
            underline_->SetEndPoint({tx + pos[i].w, 0});
            g.dc->FillRoundedRectangle(D2D1::RoundedRect({tx, cy + 26 * s, tx + pos[i].w, cy + 31 * s},
                                                         2.5f * s, 2.5f * s), underline_.Get());
        }
    }
    g.dc->PopAxisAlignedClip();
}

void Kit::section(Gfx& g, const Card& c, const std::wstring& title, float y, bool caution) {
    const float s = c.s;
    auto f = heading(24, s);
    f.spacing = 2 * s;
    f.maxWidth = c.x1 - c.x0;
    textMid(g, title, f, c.x0, y, caution ? amber() : accent(false));
    const float x = c.x0 + size(g, title, f).width + 18 * s;
    if (x < c.x1) g.dc->DrawLine({x, y}, {c.x1, y}, solid(white(0.16f)), std::max(1.f, s));
}

void Kit::backTitle(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& right) {
    const float s = c.s, titleCy = c.y + kTitleY * s;
    ID2D1SolidColorBrush* b = solid(accent(false));
    const float cx = c.x0 + 5 * s;
    g.dc->DrawLine({cx + 7 * s, titleCy - 11 * s}, {cx, titleCy}, b, 3 * s);
    g.dc->DrawLine({cx, titleCy}, {cx + 7 * s, titleCy + 11 * s}, b, 3 * s);
    Font f = heading(32, s), file = font(kUi, 20 * s);
    file.maxWidth = 280 * s;
    f.maxWidth = c.x1 - c.x0 - 52 * s - size(g, right, file).width;
    textMid(g, title, f, c.x0 + 28 * s, titleCy, white());
    textMid(g, right, file, c.x1, titleCy, muted(), 2);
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
    m.scroll = look.motion() ? approach(m.scroll, want, dt, 16) : want;
}

void Kit::beginList(Gfx& g, const Card& c, ListMotion& m, float ty, float th, double dt) {
    const float s = c.s;
    ID2D1DeviceContext* dc = g.dc;
    dc->PushAxisAlignedClip(D2D1::RectF(c.x, listTop(c) - 4 * s, c.r, listBottom(c)), D2D1_ANTIALIAS_MODE_ALIASED);
    if (th <= 0) return;
    if (m.hlY < 0 || !look.motion()) m.hlY = ty, m.hlH = th;
    m.hlY = approach(m.hlY, ty, dt, 22);
    m.hlH = approach(m.hlH, th, dt, 22);
    highlight_->SetStartPoint({c.x + 12 * s, 0});
    highlight_->SetEndPoint({c.r - 12 * s, 0});
    dc->FillRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(c.x + 12 * s, m.hlY + 3 * s, c.r - 12 * s, m.hlY + m.hlH - 3 * s), 13 * s,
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
    if (total > view) {
        const float start = top + view * m.scroll / total, end = start + view * view / total;
        dc->FillRoundedRectangle(D2D1::RoundedRect({c.r - 8 * s, start, c.r - 4 * s, end}, 2 * s, 2 * s),
                                 solid(white(0.42f)));
    }
    dc->PopAxisAlignedClip();
}

// ---- Rows -------------------------------------------------------------------------------------------------------

void Kit::toggle(Gfx& g, float right, float cy, float knob, bool onLight) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    const float w = 64 * s, h = 36 * s, x = right - w, y = cy - h / 2;
    switchGlow_.draw(dc, x, y, knob * (onLight ? 0.14f : 0.46f), 0);
    const D2D1_ROUNDED_RECT track = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), h / 2, h / 2);
    dc->FillRoundedRectangle(track, solid(onLight ? ink(0.16f) : white(0.16f)));
    if (knob > 0.003f) dc->FillRoundedRectangle(track, solid(withA(onLight ? accent(true) : rgba(kPink), knob)));
    const float r = 14 * s, kx = x + h / 2 + knob * (w - h);
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy + 1.5f * s), r + 0.5f * s, r + 0.5f * s),
                    solid(D2D1::ColorF(0, 0, 0, 0.22f)));
    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, cy), r, r), solid(white()));
}

float Kit::chip(Gfx& g, const std::wstring& label, float right, float cy, int style, double t) {
    const float s = s_;
    const Font f = font(L"Bahnschrift", 19 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0.5f * s);
    const float tw = size(g, label, f).width;
    const float h = (style == kChipWhite ? 34 : 40) * s, w = std::max(h, tw + 2 * (style == kChipWhite ? 10 : 14) * s);
    const D2D1_ROUNDED_RECT r = D2D1::RoundedRect(D2D1::RectF(right - w, cy - h / 2, right, cy + h / 2), 8 * s, 8 * s);
    D2D1_COLOR_F fill, line, txt;
    switch (style) {
    case kChipLight: fill = ink(0.06f); line = ink(0.25f); txt = ink(); break;
    case kChipWaiting: {
        float pulse = !look.motion() ? 1 : 0.75f + 0.25f * static_cast<float>(std::sin(t * 6));
        fill = withA(accent(true), 0.7f + pulse * 0.3f);
        line = rgba(255, 160, 210, 1);
        txt = white();
        break;
    }
    case kChipWhite: fill = rgba(255, 239, 244); line = white(0); txt = ink(); break;
    case kChipClash: fill = amber(0.16f); line = amber(0.9f); txt = amber(); break;
    case kChipClashLight: fill = rgba(255, 170, 60, 0.22f); line = rgba(205, 120, 0); txt = rgba(150, 82, 0); break;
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
    const Font letterF = font(L"Bahnschrift", (letter.size()>1 ? 19 : 24) * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    const float cs = 46 * s, ctop = cy - cs / 2;
    const Rgb c = kPalette[color];
    chipGlow_[color].draw(dc, cx, ctop, k * (hl ? 0.18f : 0.42f) * lit, 0);
    const D2D1_COLOR_F chipC = rgba(c.r * k + 88 * (1 - k), c.g * k + 82 * (1 - k), c.b * k + 118 * (1 - k));
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx, ctop, cx + cs, ctop + cs), 13 * s, 13 * s),
                             solid(chipC));
    textMid(g, letter, letterF, cx + cs / 2, cy, k > 0.65f ? ink() : white(), 1);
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
    Font valueF = font(kUi, 25 * s);
    valueF.maxWidth = 224 * s - vw;
    textMid(g, value, valueF, countR - vw - 18 * s, cy, fg, 2);
}

float Kit::slider(Gfx& g, float x1, float cy, float shown, bool hl, const std::wstring& label, D2D1_COLOR_F fg,
                  float mark) {
    ID2D1DeviceContext* dc = g.dc;
    const float s = s_;
    Font valueF = font(kUi, 24 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    valueF.maxWidth = 190 * s;
    const float tl = x1 - 310 * s, th = 8 * s;
    const float tr_ = x1 - std::max(112 * s, size(g, label, valueF).width + 26 * s), tw = tr_ - tl;
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, tr_, cy + th / 2), th / 2, th / 2),
                             solid(hl ? ink(0.15f) : white(0.2f)));
    const float fx = tl + tw * shown;
    dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(tl, cy - th / 2, fx, cy + th / 2), th / 2, th / 2),
                             solid(hl ? accent(true) : rgba(kPink)));
    if (mark >= 0) {
        const float mx = tl + tw * std::min(1.f, mark);
        dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(mx - 1.25f * s, cy - 11 * s, mx + 1.25f * s, cy + 11 * s),
                                                   1.25f * s, 1.25f * s),
                                 solid(hl ? ink(0.45f) : white(0.55f)));
    }
    const float kr = 12 * s;
    dc->FillEllipse(D2D1::Ellipse({fx, cy + 1.5f * s}, kr + 0.5f * s, kr + 0.5f * s), solid(D2D1::ColorF(0, 0, 0, 0.22f)));
    dc->FillEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(white()));
    if (hl) dc->DrawEllipse(D2D1::Ellipse({fx, cy}, kr, kr), solid(accent(true)), std::max(1.f, s));
    textMid(g, label, valueF, x1, cy, fg, 2);
    return tl;
}

void Kit::separator(Gfx& g, float x0, float x1, float y) {
    g.dc->DrawLine({x0, y}, {x1, y}, solid(white(0.105f)), std::max(1.f, s_));
}

void Kit::chevron(Gfx& g, float x, float cy, D2D1_COLOR_F c) {
    const float s = s_;
    ID2D1SolidColorBrush* b = solid(c);
    g.dc->DrawLine({x, cy - 8 * s}, {x + 7 * s, cy}, b, 2.5f * s);
    g.dc->DrawLine({x + 7 * s, cy}, {x, cy + 8 * s}, b, 2.5f * s);
}

// ---- Detail, footer, toast --------------------------------------------------------------------------------------

void Kit::detail(Gfx& g, const Card& c, const std::wstring& title, const std::wstring& meta, const std::wstring& body,
                 const std::wstring& status, Tone tone, float previewWidth) {
    auto* dc = g.dc;
    const float s = c.s, x0 = c.x0, x1 = c.x1, dy = listBottom(c), end = c.b - kFootH * s;
    dc->FillRectangle({c.x + s, dy, c.r - s, end}, solid(ink(0.42f)));
    separator(g, x0, x1, dy);
    underline_->SetStartPoint({x0, 0});
    underline_->SetEndPoint({x0 + 92 * s, 0});
    dc->FillRectangle({x0, dy, x0 + 92 * s, dy + 4 * s}, underline_.Get());
    Font titleF = heading(29, s);
    titleF.maxWidth = std::max(100 * s, x1 - x0 - previewWidth);
    textMid(g, title, titleF, x0, dy + 38 * s, white());
    Font metaF = font(kUi, 19 * s);
    metaF.maxWidth = x1 - x0;
    textMid(g, meta, metaF, x0, dy + 71 * s, muted());

    float limit = end - 12 * s;
    if (!status.empty()) {
        auto f = font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0 - 57 * s, true);
        f.maxHeight = 60 * s;
        const float h = size(g, status, f).height + 16 * s, cy = limit - h / 2;
        const auto band = D2D1::RoundedRect({x0, limit - h, x1, limit}, 11 * s, 11 * s);
        dc->FillRoundedRectangle(band, solid(withA(toneColor(tone), 0.12f)));
        noticeMark(dc, brush_.Get(), x0 + 24 * s, cy, 12 * s, tone);
        textMid(g, status, f, x0 + 45 * s, cy, toneColor(tone));
        limit -= h + 8 * s;
    }
    Font bodyF = font(kUi, 22 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, x1 - x0, true);
    bodyF.maxHeight = std::max(32 * s, limit - dy - 93 * s);
    text(g, body, bodyF, x0, dy + 93 * s, white(0.91f));
}

void Kit::footer(Gfx& g, const Card& c, const std::vector<Hint>& hints, const std::wstring& always, double t) {
    const float s = c.s;
    separator(g, c.x0, c.x1, c.b - kFootH * s);
    const Font hintF = heading(hints.size()>3 ? 21.f : 24.f, s);
    const float fy = c.b - kFootH * s / 2;
    float hx = c.x1;
    for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
        float cw = chip(g, it->key, hx, fy, kChipWhite, t);
        float lw = size(g, it->what, hintF).width;
        textMid(g, it->what, hintF, hx - cw - 10 * s, fy, white(), 2);
        hx -= cw + 10 * s + lw + (hints.size()>3 ? 16 : 28) * s;
    }
    // Left out when the hints need the room.
    const Font alwaysF = font(kUi, 19 * s);
    if (c.x0 + size(g, always, alwaysF).width + 16 * s < hx) textMid(g, always, alwaysF, c.x0, fy, muted());
}

}  // namespace luz::ui
