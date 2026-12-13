// LuzMenu's HUD: smallF displays at the right edge of the game while the card is closed, in the look of the Luz
// notices (night blue, a fine light edge, Bahnschrift titles in the tone's colour). Each is switched on the HUD tab
// and kept in LuzMenu.ini under [hud]; what they show comes from the script thread's snapshot.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "menu/menu.h"
#include "ui/notice.h"
#include "ui/style.h"

namespace luz::menu {

using namespace luz::ui;

namespace {

std::wstring fixed(double v, int digits, bool de) {
    wchar_t b[48];
    swprintf_s(b, L"%.*f", digits, v);
    std::wstring s = b;
    if (de)
        for (wchar_t &c : s)
            if (c == L'.') c = L',';
    for (wchar_t &c : s)
        if (c == L'-') c = L'\x2212';
    return s;
}

std::wstring clock(double seconds) {
    const int s = static_cast<int>(std::max(0.0, seconds));
    wchar_t b[32];
    if (s >= 3600)
        swprintf_s(b, L"%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else
        swprintf_s(b, L"%d:%02d", s / 60, s % 60);
    return b;
}

// The compass point for a heading (degrees, counter-clockwise from north; game.cpp converts the game's radians).
const wchar_t *compass(float heading, bool de) {
    static const wchar_t *en[8] = {L"N", L"NW", L"W", L"SW", L"S", L"SE", L"E", L"NE"};
    static const wchar_t *ge[8] = {L"N", L"NW", L"W", L"SW", L"S", L"SO", L"O", L"NO"};
    float h = std::fmod(heading, 360.f);
    if (h < 0) h += 360;
    const int i = static_cast<int>((h + 22.5f) / 45.f) % 8;
    return de ? ge[i] : en[i];
}

} // namespace

void MenuScreen::trackWanted(double t) {
    if (!snap_.inWorld) {
        wantedSeen_ = 0;
        wantedSince_ = -1;
        escapedAt_ = -10;
        fpsSampleAt_ = -1;
        return;
    }
    if (hud_.fps && snap_.fps > 0 && t >= fpsSampleAt_) {
        if (fpsSampleAt_ < 0 || t - fpsSampleAt_ > 2)
            std::fill_n(fpsHistory_, 24, 0.f);
        else {
            for (int i = 1; i < 24; ++i)
                fpsHistory_[i - 1] = fpsHistory_[i];
        }
        fpsHistory_[23] = snap_.fps;
        fpsSampleAt_ = t + 0.5;
    }
    const int w = snap_.wanted;
    if (w > 0 && wantedSeen_ == 0) wantedSince_ = t;
    if (w == 0 && wantedSeen_ > 0 && wantedSince_ >= 0) {
        escapedAt_ = t;
        escapedAfter_ = t - wantedSince_;
        wantedSince_ = -1;
    }
    wantedSeen_ = w;
}

void MenuScreen::paintHud(Gfx &g, float w, float h, double t, float alpha) {
    if (!snap_.inWorld || !hud_.speed || snap_.speed < 0) speedFrameAt_ = -1;
    if (alpha <= 0.003f || !snap_.inWorld) return;
    const bool de = lang_ == "de", mph = hud_.unit == 1;
    const bool chase = snap_.wanted > 0 && wantedSince_ >= 0, escaped = !chase && t - escapedAt_ < 6;
    auto *dc = g.dc;
    const float s = kit_.scale();
    const float margin = kMargin * s, right = w - margin;
    const float reserved = std::max(margin, static_cast<float>(feed().reservedHeight) * s);
    const float room = h - margin - reserved;
    if (room <= 0) return;

    // Calculate in design units first. On a busy screen compact the dial before scaling the stack.
    enum KindHud { Speed, Vitals, Coords, Fps, Wanted, Pins };
    struct Panel {
        KindHud kind;
        float height;
    };
    Panel panels[6]{};
    int count = 0, pinnedCount = 0;
    int pins[kLiveCount]{};
    for (int l = 0; l < kLiveCount; ++l) {
        pins[l] = shared_->pinned[l].load();
        if (pins[l] != kUnpinned) ++pinnedCount;
    }
    bool dial = hud_.dial == 0;
    if (hud_.speed && snap_.speed >= 0 && (snap_.inVehicle || !hud_.vehiclesOnly))
        panels[count++] = {Speed, dial ? 250.f : 100.f};
    if (hud_.vitals && (snap_.healthMax > 0 || snap_.staminaMax > 0)) panels[count++] = {Vitals, 90};
    if (hud_.coords && snap_.posKnown) panels[count++] = {Coords, 114};
    if (hud_.fps && snap_.fps > 0) panels[count++] = {Fps, 64};
    if (hud_.wanted && (chase || escaped)) panels[count++] = {Wanted, 88};
    if (hud_.pins && pinnedCount) panels[count++] = {Pins, 55.f + 36 * pinnedCount};
    if (!count) return;
    float total = -12;
    for (int i = 0; i < count; ++i)
        total += panels[i].height + 12;
    const float requested = s * (hud_.size == 0 ? 0.8f : hud_.size == 2 ? 1.25f : 1.f);
    if (dial && panels[0].kind == Speed && total * requested > room) {
        dial = false;
        total -= 150;
        panels[0].height = 100;
    }
    const float k = std::min(requested, room / total), width = 324 * k;
    total *= k;
    float y = hud_.place == 0 ? h * 0.16f : hud_.place == 1 ? (h - total) / 2 : h - margin - total;
    y = std::max(reserved, std::min(y, h - margin - total));
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), alpha),
                  nullptr);
    const Font title = heading(21, k), number = font(L"Bahnschrift", 33 * k, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    const Font value = font(kUi, 21 * k, DWRITE_FONT_WEIGHT_SEMI_BOLD), smallF = font(kUi, 19 * k);
    const float left = right - width, x0 = left + 22 * k, x1 = right - 22 * k, mid = (left + right) / 2;
    const auto pink = accent(false), lilac = toneColor(Tone::Info);
    const float glow = kit_.look.neon / 100.f;
    auto stroke = [&](float x, float yy, float xx, float end, D2D1_COLOR_F color, float thickness) {
        dc->DrawLine({x, yy}, {xx, end}, kit_.solid(color), thickness * k);
    };
    for (int index = 0; index < count; ++index) {
        const auto p = panels[index];
        const float height = p.height * k;
        const auto frame = D2D1::RoundedRect({left, y, right, y + height}, 20 * k, 20 * k);
        dc->FillRoundedRectangle(frame, kit_.solid(rgba(21, 18, 42, 1.f - kit_.look.transparency * 0.006f)));
        dc->DrawRoundedRectangle(frame, kit_.solid(white(0.24f)), 1.4f * k);
        switch (p.kind) {
        case Speed: {
            const float v = snap_.speed * (mph ? 2.23694f : 3.6f);
            const int limit = snap_.inVehicle ? (mph ? 180 : 300) : (mph ? 25 : 40);
            const float f = clamp01(v / limit);
            // Filter only the readout. Keep the dial responsive and the trip distance independent.
            const double dt = t - speedFrameAt_;
            const bool reset = speedFrameAt_ < 0 || dt < 0 || dt > 0.5 ||
                               mph != speedMph_ || snap_.inVehicle != speedDriving_;
            speedFrameAt_ = t;
            speedMph_ = mph;
            speedDriving_ = snap_.inVehicle;
            displaySpeed_ = reset ? v : displaySpeed_ + (v - displaySpeed_) *
                                                       static_cast<float>(1 - std::exp(-dt / 0.11));
            // A dead band on both sides of the rounding boundary prevents 79/80 chatter.
            if (reset || t - speedDigitsAt_ >= 0.10) {
                if (reset || std::abs(displaySpeed_ - speedDigits_) >= 0.8f || v < 0.3f) {
                    speedDigits_ = v < 0.3f ? 0 : static_cast<int>(std::lround(displaySpeed_));
                    speedDigitsAt_ = t;
                }
            }
            const auto digits = std::to_wstring(speedDigits_);
            const auto unit = mph ? L"mph" : L"km/h";
            const auto trip = fixed(snap_.tripMetres / (mph ? 1609.344 : 1000.), 2, de) + (mph ? L" mi" : L" km");
            const auto icon = snap_.inVehicle ? Icon::Car : Icon::Player;
            if (!dial) {
                kit_.icon(g, icon, x0 + 15 * k, y + 31 * k, 32 * k, pink);
                kit_.textMid(g, trip, smallF, x0 + 42 * k, y + 31 * k, muted());
                kit_.textMid(g, digits, font(L"Bahnschrift", 48 * k, DWRITE_FONT_WEIGHT_BOLD), x1, y + 38 * k, white(),
                             2);
                kit_.textMid(g, unit, value, x1, y + 73 * k, pink, 2);
                bar(g, x0, y + 69 * k, 164 * k, 7 * k, f, f > 0.85f ? amber() : pink, white(0.15f));
                break;
            }
            // A 244-degree dial. The white index moves continuously between the coloured graduations.
            const float cy = y + 141 * k;
            auto polar = [&](float u, float radius) {
                const float a = (148 + 244 * u) * 0.017453293f;
                return D2D1::Point2F(mid + radius * k * std::cos(a), cy + radius * k * std::sin(a));
            };
            for (int i = 0; i <= 60; ++i) {
                const float u = i / 60.f;
                const auto a = polar(u, i % 5 ? 105.f : 98.f), b = polar(u, 118);
                const auto color = u < 0.5f ? rgba(100 + 310 * u, 232 - 250 * u, 224 - 78 * u)
                                            : rgba(255, 107 + 190 * (u - 0.5f), 185 - 180 * (u - 0.5f));
                const bool lit = f > 0 && u <= f;
                if (lit && glow > 0) stroke(a.x, a.y, b.x, b.y, withA(color, 0.2f * glow), 9);
                stroke(a.x, a.y, b.x, b.y, lit ? color : withA(color, i % 5 ? 0.25f : 0.54f), i % 5 ? 4.1f : 5);
            }
            const auto a = polar(f, 94), b = polar(f, 123);
            stroke(a.x, a.y, b.x, b.y, white(), 3);
            dc->FillEllipse(D2D1::Ellipse(b, 4 * k, 4 * k), kit_.solid(white()));
            kit_.icon(g, icon, mid, y + 71 * k, 32 * k, pink);
            kit_.textMid(g, digits, font(L"Bahnschrift", 78 * k, DWRITE_FONT_WEIGHT_BOLD), mid, cy - 10 * k, white(),
                         1);
            kit_.textMid(g, unit, value, mid, cy + 35 * k, pink, 1);
            kit_.textMid(g, L"0", smallF, x0 + 36 * k, y + 222 * k, muted(), 1);
            kit_.textMid(g, std::to_wstring(limit), smallF, x1 - 36 * k, y + 222 * k, muted(), 1);
            kit_.textMid(g, trip, value, mid, y + 220 * k, white(0.93f), 1);
            break;
        }
        case Vitals: {
            for (int i = 0; i < 2; ++i) {
                const int v = liveValue(snap_, i ? kStamina : kHealth);
                const float cy = y + (27 + 36 * i) * k;
                const float f = v < 0 ? 0 : i ? v / 1000.f : v / std::max(1.f, snap_.healthMax);
                const auto color = i ? green() : f < 0.25f ? amber() : pink;
                if (!i)
                    kit_.icon(g, Icon::Health, x0 + 13 * k, cy, 27 * k, color);
                else {
                    stroke(x0 + 17 * k, cy - 11 * k, x0 + 7 * k, cy + 1 * k, color, 3);
                    stroke(x0 + 6 * k, cy, x0 + 20 * k, cy, color, 3);
                    stroke(x0 + 19 * k, cy - k, x0 + 9 * k, cy + 11 * k, color, 3);
                }
                bar(g, x0 + 42 * k, cy, 150 * k, 7 * k, f, color, white(0.16f));
                kit_.textMid(g, v < 0 ? L"\u2013" : formatValue(v, i ? Unit::Permille : Unit::Count, de), value, x1, cy,
                             white(), 2);
            }
            break;
        }
        case Coords: {
            kit_.icon(g, Icon::Place, x0 + 11 * k, y + 27 * k, 24 * k, lilac);
            kit_.textMid(g, upper(tr(L"Position")), title, x0 + 33 * k, y + 27 * k, lilac);
            const float hd = std::fmod(std::fmod(snap_.heading, 360.f) + 360.f, 360.f);
            const auto dir =
                std::wstring(compass(hd, de)) + L"  " + std::to_wstring(int(std::lround(hd)) % 360) + L"\u00b0";
            kit_.textMid(g, dir, smallF, x1 - 34 * k, y + 27 * k, white(), 2);
            const float a = hd * 0.017453293f, ux = -std::sin(a) * k, uy = -std::cos(a) * k;
            const float cx = x1 - 10 * k, cy = y + 27 * k;
            for (int side : {-1, 1})
                stroke(cx + ux * 11, cy + uy * 11, cx - ux * 7 + side * uy * 7, cy - uy * 7 - side * ux * 7, lilac,
                       2.7f);
            for (int i = 0; i < 3; ++i) {
                const float x = x0 + 99 * k * i;
                kit_.textMid(g, std::wstring(1, wchar_t(L'X' + i)), title, x, y + 59 * k, muted());
                Font num = value;
                num.maxWidth = 94 * k;
                kit_.textMid(g,
                             fixed(i == 0   ? snap_.x
                                   : i == 1 ? snap_.y
                                            : snap_.z,
                                   1, de),
                             num, x, y + 86 * k, white());
            }
            break;
        }
        case Fps: {
            const auto col = snap_.fps >= 55 ? green() : snap_.fps >= 30 ? amber() : toneColor(Tone::Error);
            kit_.textMid(g, L"FPS", title, x0, y + 32 * k, col);
            const auto first = std::find_if(fpsHistory_, fpsHistory_ + 24, [](float v) { return v > 0; });
            if (first == fpsHistory_ + 24) break;
            const auto mm = std::minmax_element(first, fpsHistory_ + 24);
            const float low = std::max(0.f, *mm.first - 5), range = *mm.second + 5 - low;
            for (int i = 0; i < 24; ++i) {
                const float x = x0 + (56 + 6.3f * i) * k, bottom = y + 48 * k;
                if (fpsHistory_[i] <= 0) {
                    stroke(x, bottom, x, bottom - 4 * k, white(0.15f), 4);
                    continue;
                }
                stroke(x, bottom, x, bottom - (5 + 27 * (fpsHistory_[i] - low) / range) * k,
                       withA(col, 0.35f + i * 0.028f), 4);
            }
            kit_.textMid(g, std::to_wstring(int(std::lround(snap_.fps))), number, x1, y + 32 * k, white(), 2);
            break;
        }
        case Wanted: {
            const auto col = chase ? amber() : green();
            kit_.icon(g, chase ? Icon::Clock : Icon::Check, x0 + 11 * k, y + 27 * k, 24 * k, col);
            kit_.textMid(g, tr(chase ? L"WANTED" : L"ESCAPED"), title, x0 + 34 * k, y + 27 * k, col);
            if (chase) stars(g, x1, y + 28 * k, snap_.wanted, 21 * k, 1, false);
            kit_.textMid(g, de ? L"Fahndungsdauer" : L"Chase time", smallF, x0, y + 61 * k, muted());
            kit_.textMid(g, clock(chase ? t - wantedSince_ : escapedAfter_), number, x1, y + 60 * k, white(), 2);
            if (!chase)
                bar(g, x0, y + height - 4 * k, x1 - x0, 3 * k, clamp01(1 - (t - escapedAt_) / 6), green(), white(0.1f));
            break;
        }
        case Pins: {
            kit_.icon(g, Icon::Pin, x0 + 11 * k, y + 27 * k, 24 * k, pink);
            kit_.textMid(g, tr(L"PINNED"), title, x0 + 34 * k, y + 27 * k, pink);
            float cy = y + 63 * k;
            for (int l = 0; l < kLiveCount; ++l) {
                const int v = pins[l];
                if (v == kUnpinned) continue;
                const auto label = l == kHealth      ? tr(L"Health")
                                   : l == kStamina   ? tr(L"Stamina")
                                   : l == kWanted    ? tr(L"Wanted level")
                                   : l == kCash      ? tr(L"Cash")
                                   : l == kVehBody   ? tr(L"Body")
                                   : l == kVehEngine ? tr(L"Engine")
                                   : l == kCruise    ? tr(L"Cruise control")
                                                     : tr(L"Vital " + std::to_wstring(l - kVital0 + 1));
                kit_.textMid(g, label, smallF, x0, cy, white(0.9f));
                if (l == kWanted)
                    stars(g, x1, cy, v, 18 * k, 1, false);
                else
                    kit_.textMid(g, formatValue(v, kLiveRange[l].unit, de), value, x1, cy, white(), 2);
                cy += 36 * k;
            }
            break;
        }
        }
        y += height + 12 * k;
    }
    dc->PopLayer();
}

} // namespace luz::menu
