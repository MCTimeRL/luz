// luzui's look: the colours, fonts, sizes and motion that Luz and LuzMenu share, so both are the same card.
// Everything is laid out at 1440p and drawn times s = height / 1440.
#pragma once
#include <windows.h>

#include <cmath>
#include <string>

#include "ui/neon.h"
#include "ui/notice.h"

namespace luz::ui {

constexpr Rgb kPink{255, 90, 163}, kAqua{94, 231, 221}, kAmber{255, 194, 110}, kViolet{185, 151, 255},
    kCoral{255, 128, 124};
constexpr Rgb kPalette[5] = {kPink, kAqua, kAmber, kViolet, kCoral};
constexpr const wchar_t* kUi = L"Segoe UI Variable Text";
constexpr const wchar_t* kUiDisplay = L"Segoe UI Variable Display";
constexpr const wchar_t* kIcons = L"Segoe Fluent Icons";

// Layout at 1440p.
constexpr float kCardW = 780, kMargin = 48, kRadius = 24, kPad = 40;
constexpr float kTitleY = 174, kListY = 218, kDetailH = 250, kFootH = 84;
constexpr float kModRowH = 88, kSetRowH = 70, kHeadRowH = 64;

inline D2D1_COLOR_F rgba(float r, float g, float b, float a = 1) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}
inline D2D1_COLOR_F rgba(Rgb c, float a = 1) { return rgba(c.r, c.g, c.b, a); }
inline D2D1_COLOR_F white(float a = 1) { return D2D1::ColorF(1, 1, 1, a); }
inline D2D1_COLOR_F ink(float a = 1) { return rgba(27, 21, 48, a); }
inline D2D1_COLOR_F withA(D2D1_COLOR_F c, float a) { return D2D1::ColorF(c.r, c.g, c.b, c.a * a); }
inline D2D1_COLOR_F amber(float a = 1) { return withA(toneColor(Tone::Warning), a); }
inline D2D1_COLOR_F muted() { return rgba(210, 207, 232, 0.9f); }
inline D2D1_COLOR_F accent(bool light) { return light ? rgba(179, 23, 100) : rgba(255, 134, 184); }
inline D2D1_COLOR_F green(float a = 1) { return withA(toneColor(Tone::Success), a); }

inline std::wstring upper(const std::wstring& s) {
    if (s.empty()) return s;
    std::wstring out(s.size() + 8, L'\0');
    int n = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_UPPERCASE, s.c_str(), static_cast<int>(s.size()), out.data(),
                          static_cast<int>(out.size()), nullptr, nullptr, 0);
    out.resize(n > 0 ? n : 0);
    return out;
}

inline std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

inline std::string utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

inline float clamp01(double v) { return static_cast<float>(v < 0 ? 0 : v > 1 ? 1 : v); }
inline float easeOut(float v) { return 1 - (1 - v) * (1 - v) * (1 - v); }
inline float approach(float v, float to, double dt, double rate) {
    return v + (to - v) * (1 - static_cast<float>(std::exp(-dt * rate)));
}

// A neon tube starting: it stutters, then holds.
inline float ignite(double dt) {
    static const struct {
        float t, v;
    } keys[] = {{0, 0}, {0.04f, 0.8f}, {0.07f, 0.1f}, {0.12f, 1}, {0.15f, 0.3f}, {0.22f, 1}};
    float v = 0;
    for (const auto& k : keys)
        if (dt >= k.t) v = k.v;
    return v;
}

inline Font font(const wchar_t* family, float size, DWRITE_FONT_WEIGHT w = DWRITE_FONT_WEIGHT_NORMAL,
                 DWRITE_FONT_STRETCH st = DWRITE_FONT_STRETCH_NORMAL, float spacing = 0, float maxWidth = 0,
                 bool wrap = false) {
    Font f;
    f.family = family;
    f.size = size;
    f.weight = w;
    f.stretch = st;
    f.spacing = spacing;
    f.maxWidth = maxWidth;
    f.wrap = wrap;
    return f;
}

inline Font heading(float size, float s) {
    return font(L"Bahnschrift", size * s, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STRETCH_CONDENSED, 0.5f * s);
}

}  // namespace luz::ui
