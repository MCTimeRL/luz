#include "ui/kit.h"

#include <wincodec.h>
#include <algorithm>
#include <cmath>

using Microsoft::WRL::ComPtr;

namespace luz::ui {

// All icons use the same 24-unit grid. Their origin is the centre of the visual slot.
void Kit::icon(Gfx &g, Icon id, float cx, float cy, float size, D2D1_COLOR_F color, bool filled) {
    auto *dc = g.dc;
    auto *b = solid(color);
    const float s = size / 24;
    auto pt = [&](float x, float y) { return D2D1::Point2F(cx + (x - 12) * s, cy + (y - 12) * s); };
    auto line = [&](float x, float y, float X, float Y, float stroke = 1.8f) {
        dc->DrawLine(pt(x, y), pt(X, Y), b, stroke * s);
    };
    auto ring = [&](float x, float y, float r, bool fill = false) {
        const auto shape = D2D1::Ellipse(pt(x, y), r * s, r * s);
        if (fill)
            dc->FillEllipse(shape, b);
        else
            dc->DrawEllipse(shape, b, 1.8f * s);
    };
    auto rect = [&](float x, float y, float X, float Y, float r) {
        auto a = pt(x, y), z = pt(X, Y);
        dc->DrawRoundedRectangle(D2D1::RoundedRect({a.x, a.y, z.x, z.y}, r * s, r * s), b, 1.8f * s);
    };
    auto path = [&](std::initializer_list<D2D1_POINT_2F> points) {
        auto p = points.begin();
        for (auto q = p + 1; q != points.end(); p = q++)
            line(p->x, p->y, q->x, q->y);
    };
    constexpr float tau = 6.283185307f;
    switch (id) {
    case Icon::Player:
        ring(12, 7, 4.4f);
        rect(3, 14, 21, 21.5f, 3.8f);
        break;
    case Icon::Car:
        path({{2, 16}, {2, 12}, {6, 11}, {10, 6}, {16, 6}, {20, 11}, {22, 12}, {22, 16}, {20, 16}});
        line(6, 11, 20, 11);
        line(14, 6, 14, 11);
        line(8, 16, 16, 16);
        ring(5.5f, 16.5f, 2.4f);
        ring(18.5f, 16.5f, 2.4f);
        break;
    case Icon::Place:
        ring(12, 9, 3);
        path({{12, 22}, {6, 14}, {5, 10}, {6, 6}, {9, 3}, {15, 3}, {18, 6}, {19, 10}, {18, 14}, {12, 22}});
        break;
    case Icon::World:
        ring(12, 12, 10);
        path({{4, 17}, {11, 16}, {19, 18}});
        line(10, 16, 12, 9);
        path({{5, 11}, {9, 8}, {12, 9}, {16, 7}, {19, 10}});
        path({{9, 5}, {12, 9}, {16, 12}});
        break;
    case Icon::Weather:
        ring(8, 9, 4);
        line(8, 1, 8, 3);
        line(1, 9, 2, 9);
        line(3, 3, 4, 4);
        line(13, 4, 15, 2);
        path(
            {{7, 20}, {4, 18}, {5, 15}, {10, 14}, {12, 10}, {16, 10}, {19, 14}, {22, 15}, {22, 18}, {20, 20}, {7, 20}});
        break;
    case Icon::Clock:
    case Icon::History:
        ring(12, 12, 9.5f);
        path({{12, 5}, {12, 12}, {16, 15}});
        if (id == Icon::History) path({{1, 4}, {2, 10}, {7, 8}});
        break;
    case Icon::Camera:
        rect(2, 10, 16, 21, 2);
        path({{16, 14}, {22, 11}, {22, 20}, {16, 17}});
        ring(6, 6, 3);
        ring(13, 6, 3);
        break;
    case Icon::Profile:
        rect(2, 4, 22, 20, 3);
        ring(8, 10, 2);
        line(5, 15, 11, 15);
        line(14, 10, 19, 10);
        line(14, 14, 18, 14);
        break;
    case Icon::Mods:
        path({{2, 7}, {12, 2}, {22, 7}, {12, 12}, {2, 7}});
        path({{2, 12}, {12, 17}, {22, 12}});
        path({{2, 17}, {12, 22}, {22, 17}});
        break;
    case Icon::Settings:
        ring(12, 12, 7.6f);
        ring(12, 12, 3);
        for (int i = 0; i < 8; ++i) {
            float x = std::cos(i * tau / 8), y = std::sin(i * tau / 8);
            line(12 + 7 * x, 12 + 7 * y, 12 + 11 * x, 12 + 11 * y, 3.5f);
        }
        break;
    case Icon::Star: {
        D2D1_POINT_2F p[10];
        for (int i = 0; i < 10; ++i) {
            const float a = i * tau / 10, r = i % 2 ? 5.3f : 10.8f;
            p[i] = pt(12 + r * std::sin(a), 12 - r * std::cos(a));
        }
        ComPtr<ID2D1PathGeometry> star;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(g.d2d->CreatePathGeometry(&star)) || FAILED(star->Open(&sink))) break;
        sink->BeginFigure(p[0], D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(p + 1, 9);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if (SUCCEEDED(sink->Close())) {
            if (filled)
                dc->FillGeometry(star.Get(), b);
            else
                dc->DrawGeometry(star.Get(), b, 1.6f * s);
        }
        break;
    }
    case Icon::Health:
        path({{12, 21}, {3, 12}, {2, 8}, {4, 4}, {9, 4}, {12, 7}, {15, 4}, {20, 4}, {22, 8}, {21, 12}, {12, 21}});
        line(8, 12, 16, 12);
        line(12, 9, 12, 15);
        break;
    case Icon::Cash:
        rect(2, 5, 22, 19, 2);
        ring(12, 12, 3.6f);
        ring(5, 12, 1, true);
        ring(19, 12, 1, true);
        break;
    case Icon::Conflict:
        path({{12, 2}, {1.5f, 21}, {22.5f, 21}, {12, 2}});
        line(12, 9, 12, 14, 2.2f);
        ring(12, 17, 1.15f, true);
        break;
    case Icon::System:
        path({{12, 2}, {4, 5}, {4, 13}, {6, 17}, {12, 22}, {18, 17}, {20, 13}, {20, 5}, {12, 2}});
        path({{8, 11}, {11, 14}, {16, 9}});
        break;
    case Icon::Hud:
        rect(2, 4, 22, 19, 3);
        line(5, 15, 9, 15);
        line(12, 15, 19, 15);
        line(5, 8, 12, 8);
        break;
    case Icon::Undo:
        path({{9, 4}, {3, 10}, {9, 16}});
        path({{3, 10}, {16, 10}, {20, 13}, {20, 17}, {17, 20}, {12, 20}});
        break;
    case Icon::Check:
        path({{3, 12}, {10, 19}, {21, 5}});
        break;
    case Icon::Plus:
        line(3, 12, 21, 12);
        line(12, 3, 12, 21);
        break;
    case Icon::Pin:
        path({{6, 3}, {18, 3}, {16, 10}, {19, 14}, {5, 14}, {8, 10}, {6, 3}});
        line(12, 14, 12, 22);
        break;
    case Icon::Play:
        path({{6, 3}, {20, 12}, {6, 21}, {6, 3}});
        break;
    case Icon::Update:
        line(12, 3, 12, 15, 2.0f);
        path({{7, 10}, {12, 15}, {17, 10}});
        path({{4, 16}, {4, 20}, {20, 20}, {20, 16}});
        break;
    }
}

// Bound the decoded surface and cache failures as well. A broken or missing logo uses the monogram.
static ID2D1Bitmap1* cachedPhoto(Gfx& g, auto& logos_, const std::wstring& path, float maxSize) {
    if (path.empty()) return nullptr;
    auto [slot, fresh] = logos_.try_emplace(path);
    auto &bitmap = slot->second;
    if (fresh) {
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICBitmapScaler> scaler;
        ComPtr<IWICFormatConverter> convert;
        UINT w = 0, h = 0;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
            FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                      WICDecodeMetadataCacheOnDemand, &decoder)) ||
            FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h)) || !w || !h || w > 4096 ||
            h > 4096 || FAILED(factory->CreateBitmapScaler(&scaler)))
            return nullptr;
        const float k = maxSize / std::max(w, h);
        if (FAILED(scaler->Initialize(frame.Get(), std::max(1u, UINT(w * k)), std::max(1u, UINT(h * k)),
                                      WICBitmapInterpolationModeFant)) ||
            FAILED(factory->CreateFormatConverter(&convert)) ||
            FAILED(convert->Initialize(scaler.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                       WICBitmapPaletteTypeMedianCut)) ||
            FAILED(g.dc->CreateBitmapFromWicBitmap(convert.Get(), nullptr, &bitmap)))
            return nullptr;
    }
    return bitmap.Get();
}

bool Kit::photo(Gfx& g, const std::wstring& path, D2D1_RECT_F dst, float alpha, bool park) {
    auto* image = cachedPhoto(g, logos_, path, park ? 960.f : 512.f);
    if (!image) return false;
    const auto size = image->GetSize();
    if (!park) {
        const float k = std::min((dst.right-dst.left)/size.width, (dst.bottom-dst.top)/size.height);
        const float x = (dst.left+dst.right)/2, y = (dst.top+dst.bottom)/2;
        g.dc->DrawBitmap(image, D2D1::RectF(x-size.width*k/2,y-size.height*k/2,x+size.width*k/2,y+size.height*k/2), alpha);
        return true;
    }
    const float ratio = (dst.right - dst.left) / (dst.bottom - dst.top);
    const float w = std::min(size.width * (park ? .51f : 1.f), size.height * ratio);
    const float h = w / ratio;
    const float x = size.width * (park ? .515f : .5f), y = size.height * (park ? .685f : .5f);
    g.dc->DrawBitmap(image, dst, alpha, D2D1_INTERPOLATION_MODE_LINEAR,
                     D2D1::RectF(x-w/2, y-h/2, x+w/2, y+h/2));
    return true;
}

bool Kit::logo(Gfx &g, const std::wstring &path, float x, float cy, bool enabled) {
    auto* bitmap = cachedPhoto(g, logos_, path, 128.f);
    if (!bitmap) return false;
    const auto sz = bitmap->GetPixelSize();
    const float k = 24 * s_ / std::max(sz.width, sz.height), cx = x + 23 * s_;
    g.dc->DrawBitmap(bitmap,
                     D2D1::RectF(cx - k * sz.width, cy - k * sz.height, cx + k * sz.width, cy + k * sz.height),
                     enabled ? 1.f : 0.55f);
    return true;
}
} // namespace luz::ui
