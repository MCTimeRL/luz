// Shared by the DirectComposition cards and LuzHook's layered window.
#pragma once
#include <d2d1.h>
#include <initializer_list>

namespace luz::ui {

enum class Tone { Info, Success, Warning, Error, Pin };

inline D2D1_COLOR_F toneColor(Tone tone) {
    switch (tone) {
    case Tone::Success: return D2D1::ColorF(0x69E7CD);
    case Tone::Warning: return D2D1::ColorF(0xFFCA81);
    case Tone::Error: return D2D1::ColorF(0xFF918D);
    case Tone::Pin: return D2D1::ColorF(0xFF86B8);
    default: return D2D1::ColorF(0xC6B5FF);
    }
}

// Geometric marks keep feedback legible without an icon font.
inline void noticeMark(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* b, float x, float y, float r, Tone tone,
                       float opacity = 1) {
    auto point = [=](float u, float v) { return D2D1::Point2F(x + u * r, y + v * r); };
    auto line = [&](float u, float v, float a, float c) { rt->DrawLine(point(u, v), point(a, c), b, r * 0.14f); };
    auto col = toneColor(tone);
    col.a = opacity;
    b->SetColor(col);
    rt->FillEllipse(D2D1::Ellipse({x, y}, r, r), b);
    b->SetColor(D2D1::ColorF(0x171427, opacity));
    if (tone == Tone::Success) {
        line(-0.49f, 0, -0.12f, 0.37f);
        line(-0.2f, 0.37f, 0.51f, -0.36f);
    } else if (tone == Tone::Error) {
        line(-0.39f, -0.39f, 0.39f, 0.39f);
        line(-0.39f, 0.39f, 0.39f, -0.39f);
    } else if (tone == Tone::Pin) {
        line(-0.32f, -0.45f, 0.32f, -0.45f);
        for (float side : {-1.f, 1.f}) line(side * 0.19f, -0.45f, side * 0.29f, 0.1f);
        line(-0.44f, 0.1f, 0.44f, 0.1f);
        line(0, 0.1f, 0, 0.6f);
    } else {
        const float dir = tone == Tone::Warning ? 1.f : -1.f;
        line(0, -0.55f * dir, 0, 0.13f * dir);
        rt->FillEllipse(D2D1::Ellipse(point(0, 0.44f * dir), r * 0.1f, r * 0.1f), b);
    }
}

inline void noticeFrame(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* b, D2D1_RECT_F box, float s, Tone tone,
                        float opacity = 1) {
    const auto rect = D2D1::RoundedRect(box, 18 * s, 18 * s);
    b->SetColor(D2D1::ColorF(0x171427, 0.92f * opacity));
    rt->FillRoundedRectangle(rect, b);
    b->SetColor(D2D1::ColorF(0xF5DFFF, 0.25f * opacity));
    rt->DrawRoundedRectangle(rect, b, 1.5f * s);
    noticeMark(rt, b, box.left + 45 * s, (box.top + box.bottom) / 2, 20 * s, tone, opacity);
}

}  // namespace luz::ui
