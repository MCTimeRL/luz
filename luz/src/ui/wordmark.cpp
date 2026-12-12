#include "ui/wordmark.h"

#include "ui/style.h"

namespace luz::ui {
namespace {
#include "ui/wordmark.inc"

using Microsoft::WRL::ComPtr;

ComPtr<ID2D1PathGeometry> sparkGeometry(ID2D1Factory* f, float k) {
    ComPtr<ID2D1PathGeometry> geo;
    ComPtr<ID2D1GeometrySink> sink;
    if (FAILED(f->CreatePathGeometry(&geo)) || FAILED(geo->Open(&sink))) return nullptr;
    for (const float* star : {kWordSpark0, kWordSpark1}) {
        sink->BeginFigure({star[0] * k, star[1] * k}, D2D1_FIGURE_BEGIN_FILLED);
        for (int i = 1; i < 8; i++) sink->AddLine({star[2 * i] * k, star[2 * i + 1] * k});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    }
    return SUCCEEDED(sink->Close()) ? geo : nullptr;
}

}  // namespace

ComPtr<ID2D1PathGeometry> wordmarkTube(ID2D1Factory* f, float k) {
    ComPtr<ID2D1PathGeometry> geo;
    ComPtr<ID2D1GeometrySink> sink;
    if (FAILED(f->CreatePathGeometry(&geo)) || FAILED(geo->Open(&sink))) return nullptr;
    bool open = false;
    for (const WordSeg& s : kWordTubePath) {
        const float* p = s.p;
        if (s.op == 'M') {
            if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->BeginFigure({p[0] * k, p[1] * k}, D2D1_FIGURE_BEGIN_HOLLOW);
            open = true;
        } else if (s.op == 'L') {
            sink->AddLine({p[0] * k, p[1] * k});
        } else if (s.op == 'C') {
            sink->AddBezier({{p[0] * k, p[1] * k}, {p[2] * k, p[3] * k}, {p[4] * k, p[5] * k}});
        }
    }
    if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
    return SUCCEEDED(sink->Close()) ? geo : nullptr;
}

bool bakeWordmark(Gfx& g, float width, float s, Sign& tube, Sign& sparks) {
    const float k = width / kWordW, h = kWordH * k;
    ComPtr<ID2D1PathGeometry> path = wordmarkTube(g.d2d, k), stars = sparkGeometry(g.d2d, k);
    ComPtr<ID2D1StrokeStyle> round;
    g.d2d->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                                         D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
                             nullptr, 0, &round);
    if (!path || !stars || !round) return false;
    const bool a = bakeShape(g, width, h, [&](ID2D1DeviceContext* dc, ID2D1Brush* b) {
        dc->DrawGeometry(path.Get(), b, kWordTube * k, round.Get());
    }, Glow{kPink, 0.55f, s}, tube);
    const bool c = bakeShape(g, width, h, [&](ID2D1DeviceContext* dc, ID2D1Brush* b) {
        dc->FillGeometry(stars.Get(), b);
    }, Glow{kAmber, 0.35f, s, false}, sparks);
    return a && c;
}

}  // namespace luz::ui
