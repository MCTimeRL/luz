#include "renderer.h"

#include <algorithm>
#include <cmath>

#include "core/self_install.h"

namespace luz::inst::ui {
namespace {

// Include the single-source Luz neon wordmark vector geometry directly (300x140 coordinate space).
#include "ui/wordmark.inc"

D2D1_COLOR_F rgba(float r, float g, float b, float a = 1.f) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}

const D2D1_COLOR_F kBgTop = rgba(14, 15, 31);
const D2D1_COLOR_F kBgBot = rgba(22, 17, 42);
const D2D1_COLOR_F kCardBg = rgba(255, 255, 255, 0.055f);
const D2D1_COLOR_F kCardBgHover = rgba(255, 255, 255, 0.085f);
const D2D1_COLOR_F kCardBorder = rgba(255, 255, 255, 0.12f);
const D2D1_COLOR_F kPink = rgba(255, 90, 163);
const D2D1_COLOR_F kPinkSoft = rgba(255, 134, 184);
const D2D1_COLOR_F kAqua = rgba(94, 231, 221);
const D2D1_COLOR_F kAmber = rgba(255, 194, 110);
const D2D1_COLOR_F kGreen = rgba(105, 230, 160);
const D2D1_COLOR_F kCoral = rgba(255, 120, 124);
const D2D1_COLOR_F kWhite = rgba(255, 255, 255, 0.96f);
const D2D1_COLOR_F kMuted = rgba(206, 203, 230, 0.78f);
const D2D1_COLOR_F kDim = rgba(186, 182, 212, 0.56f);
const D2D1_COLOR_F kInk = rgba(20, 15, 38);

const wchar_t* kFontUi = L"Segoe UI Variable Text";
const wchar_t* kFontDisplay = L"Segoe UI Variable Display";

std::wstring tr(bool de, const wchar_t* en, const wchar_t* deText) { return de ? deText : en; }

std::wstring keyBadgeFor(const std::string& id) {
    if (id == "luzhook") return L"Insert";
    if (id == "luz") return L"F3";
    if (id == "luzmenu") return L"F2";
    if (id == "luzlink") return L"F4";
    return L"";
}

std::wstring shortenMiddle(const std::wstring& path, size_t maxChars) {
    if (path.size() <= maxChars || maxChars < 16) return path;
    const size_t head = maxChars / 2 - 2;
    const size_t tail = maxChars - head - 3;
    return path.substr(0, head) + L"..." + path.substr(path.size() - tail);
}

}  // namespace

bool Renderer::init(ID2D1Factory1* d2d, IDWriteFactory1* dw) {
    d2d_ = d2d;
    dw_ = dw;
    if (!d2d_ || !dw_) return false;
    d2d_->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                                        D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
                            nullptr, 0, &roundStroke_);
    return true;
}

void Renderer::drop() {
    brush_.Reset();
    wordTube_.Reset();
    wordSparks_.Reset();
    wordmarkWidth_ = 0.f;
}

ID2D1SolidColorBrush* Renderer::solid(ID2D1DeviceContext* dc, D2D1_COLOR_F c) {
    if (!brush_) dc->CreateSolidColorBrush(c, &brush_);
    if (brush_) brush_->SetColor(c);
    return brush_.Get();
}

void Renderer::drawText(ID2D1DeviceContext* dc, const std::wstring& text, D2D1_RECT_F rect, float size,
                        DWRITE_FONT_WEIGHT weight, D2D1_COLOR_F color, DWRITE_TEXT_ALIGNMENT align,
                        const wchar_t* family, bool ellipsis) {
    if (text.empty() || !dw_) return;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmt;
    if (FAILED(dw_->CreateTextFormat(family ? family : kFontUi, nullptr, weight, DWRITE_FONT_STYLE_NORMAL,
                                     DWRITE_FONT_STRETCH_NORMAL, size, L"", &fmt)))
        return;
    fmt->SetTextAlignment(align);
    fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    fmt->SetWordWrapping(ellipsis ? DWRITE_WORD_WRAPPING_NO_WRAP : DWRITE_WORD_WRAPPING_WRAP);
    if (ellipsis) {
        DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        Microsoft::WRL::ComPtr<IDWriteInlineObject> sign;
        dw_->CreateEllipsisTrimmingSign(fmt.Get(), &sign);
        fmt->SetTrimming(&trim, sign.Get());
    }
    dc->DrawText(text.c_str(), static_cast<UINT32>(text.size()), fmt.Get(), rect, solid(dc, color));
}

void Renderer::drawWordmark(ID2D1DeviceContext* dc, float x, float y, float width, double t) {
    (void)t;
    if (!d2d_ || !roundStroke_) return;
    if (std::fabs(wordmarkWidth_ - width) > 0.5f || !wordTube_) {
        wordmarkWidth_ = width;
        const float k = width / kWordW;
        wordTube_.Reset();
        wordSparks_.Reset();
        Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
        if (SUCCEEDED(d2d_->CreatePathGeometry(&wordTube_)) && SUCCEEDED(wordTube_->Open(&sink))) {
            bool open = false;
            for (const WordSeg& seg : kWordTubePath) {
                const float* p = seg.p;
                if (seg.op == 'M') {
                    if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
                    sink->BeginFigure({p[0] * k, p[1] * k}, D2D1_FIGURE_BEGIN_HOLLOW);
                    open = true;
                } else if (seg.op == 'L') {
                    sink->AddLine({p[0] * k, p[1] * k});
                } else if (seg.op == 'C') {
                    sink->AddBezier({{p[0] * k, p[1] * k}, {p[2] * k, p[3] * k}, {p[4] * k, p[5] * k}});
                }
            }
            if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close();
        }
        Microsoft::WRL::ComPtr<ID2D1GeometrySink> ssink;
        if (SUCCEEDED(d2d_->CreatePathGeometry(&wordSparks_)) && SUCCEEDED(wordSparks_->Open(&ssink))) {
            for (const float* star : {kWordSpark0, kWordSpark1}) {
                ssink->BeginFigure({star[0] * k, star[1] * k}, D2D1_FIGURE_BEGIN_FILLED);
                for (int i = 1; i < 8; ++i) ssink->AddLine({star[2 * i] * k, star[2 * i + 1] * k});
                ssink->EndFigure(D2D1_FIGURE_END_CLOSED);
            }
            ssink->Close();
        }
    }
    const float k = width / kWordW;
    D2D1_MATRIX_3X2_F prev{};
    dc->GetTransform(&prev);
    dc->SetTransform(D2D1::Matrix3x2F::Translation(x, y) * prev);
    // Multi-pass soft neon bloom + crisp hot tube.
    if (wordTube_) {
        dc->DrawGeometry(wordTube_.Get(), solid(dc, rgba(255, 90, 163, 0.16f)), kWordTube * k * 2.8f,
                         roundStroke_.Get());
        dc->DrawGeometry(wordTube_.Get(), solid(dc, rgba(255, 90, 163, 0.34f)), kWordTube * k * 1.6f,
                         roundStroke_.Get());
        dc->DrawGeometry(wordTube_.Get(), solid(dc, kPink), kWordTube * k, roundStroke_.Get());
        dc->DrawGeometry(wordTube_.Get(), solid(dc, rgba(255, 224, 240, 0.9f)), kWordTube * k * 0.36f,
                         roundStroke_.Get());
    }
    if (wordSparks_) {
        dc->FillGeometry(wordSparks_.Get(), solid(dc, kAmber));
    }
    dc->SetTransform(prev);
}

void Renderer::drawPillButton(ID2D1DeviceContext* dc, D2D1_RECT_F r, const std::wstring& label, bool primary, bool aqua,
                              bool hovered, bool enabled, float fontSize) {
    const float rad = (r.bottom - r.top) * 0.42f;
    D2D1_COLOR_F bg, border, fg;
    if (!enabled) {
        bg = rgba(255, 255, 255, 0.04f);
        border = rgba(255, 255, 255, 0.08f);
        fg = rgba(255, 255, 255, 0.35f);
    } else if (primary) {
        bg = hovered ? rgba(255, 118, 178) : kPink;
        border = rgba(255, 185, 218, 0.7f);
        fg = kInk;
    } else if (aqua) {
        bg = hovered ? rgba(94, 231, 221, 0.24f) : rgba(94, 231, 221, 0.14f);
        border = rgba(94, 231, 221, hovered ? 0.85f : 0.55f);
        fg = kAqua;
    } else {
        bg = hovered ? rgba(255, 255, 255, 0.13f) : rgba(255, 255, 255, 0.07f);
        border = rgba(255, 255, 255, hovered ? 0.28f : 0.16f);
        fg = kWhite;
    }
    dc->FillRoundedRectangle(D2D1::RoundedRect(r, rad, rad), solid(dc, bg));
    dc->DrawRoundedRectangle(D2D1::RoundedRect(r, rad, rad), solid(dc, border), 1.0f);
    drawText(dc, label, r, fontSize, primary ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_SEMI_BOLD, fg,
             DWRITE_TEXT_ALIGNMENT_CENTER);
}

void Renderer::paint(ID2D1DeviceContext* dc, float w, float h, const UiState& s, std::vector<HitTarget>& hits) {
    hits.clear();
    const bool de = s.german;
    const auto isHover = [&](HitKind k, const std::string& id = {}) {
        return s.hoverKind == k && s.hoverId == id;
    };
    const auto addHit = [&](D2D1_RECT_F r, HitKind k, std::string id = {}, bool en = true) {
        if (s.modal == ModalKind::None) hits.push_back({r, k, std::move(id), en});
    };

    // 1. Deep night-blue gradient background + soft neon radial atmosphere.
    {
        Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
        D2D1_GRADIENT_STOP gs[2] = {{0.0f, kBgTop}, {1.0f, kBgBot}};
        if (SUCCEEDED(dc->CreateGradientStopCollection(gs, 2, &stops))) {
            Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> bg;
            if (SUCCEEDED(dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0, 0}, {w * 0.3f, h}),
                                                        stops.Get(), &bg))) {
                dc->FillRectangle({0, 0, w, h}, bg.Get());
            }
        }
        // Subtle pink top-left glow + aqua bottom-right glow.
        auto radial = [&](float cx, float cy, float rx, float ry, D2D1_COLOR_F col) {
            Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> rs;
            D2D1_GRADIENT_STOP s2[2] = {{0.f, col}, {1.f, rgba(0, 0, 0, 0)}};
            if (SUCCEEDED(dc->CreateGradientStopCollection(s2, 2, &rs))) {
                Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> rb;
                if (SUCCEEDED(dc->CreateRadialGradientBrush(
                        D2D1::RadialGradientBrushProperties({cx, cy}, {0, 0}, rx, ry), rs.Get(), &rb))) {
                    dc->FillRectangle({0, 0, w, h}, rb.Get());
                }
            }
        };
        radial(120, 40, 380, 220, rgba(255, 90, 163, 0.14f));
        radial(w - 100, h - 80, 420, 260, rgba(94, 231, 221, 0.09f));
    }

    const float pad = 28.f;
    float y = 18.f;

    // 2. Header Bar: Neon wordmark + subtitle + right controls.
    drawWordmark(dc, pad - 4.f, y - 4.f, 114.f, s.timeSec);
    drawText(dc, L"INSTALLER & UPDATER", {pad + 118.f, y + 8.f, pad + 340.f, y + 30.f}, 14.f, DWRITE_FONT_WEIGHT_BOLD,
             kWhite, DWRITE_TEXT_ALIGNMENT_LEADING, kFontDisplay);
    drawText(dc, L"VODKA  ·  v" + utf8ToWide(kInstallerVersion), {pad + 118.f, y + 28.f, pad + 360.f, y + 48.f}, 12.f,
             DWRITE_FONT_WEIGHT_NORMAL, kMuted);

    // Right header pills: Refresh, Lang (DE/EN), Channel (Pre-Release/Stable), Live status badge.
    const float btnH = 30.f;
    const float btnY = y + 11.f;
    float rx = w - pad;

    D2D1_RECT_F rRefresh{rx - 36.f, btnY, rx, btnY + btnH};
    drawPillButton(dc, rRefresh, L"↻", false, false, isHover(HitKind::RefreshCatalog), !s.busy && !s.catalogLoading, 15.f);
    addHit(rRefresh, HitKind::RefreshCatalog, {}, !s.busy && !s.catalogLoading);
    rx -= 44.f;

    D2D1_RECT_F rLang{rx - 52.f, btnY, rx, btnY + btnH};
    drawPillButton(dc, rLang, de ? L"DE" : L"EN", false, false, isHover(HitKind::ToggleLang), !s.busy, 12.5f);
    addHit(rLang, HitKind::ToggleLang, {}, !s.busy);
    rx -= 60.f;

    D2D1_RECT_F rChan{rx - 106.f, btnY, rx, btnY + btnH};
    drawPillButton(dc, rChan, s.includePrerelease ? L"Pre-Release" : L"Stable", false, s.includePrerelease,
                   isHover(HitKind::ToggleChannel), !s.busy, 12.f);
    addHit(rChan, HitKind::ToggleChannel, {}, !s.busy);
    rx -= 116.f;

    // Live game status chip
    if (s.liveGame.running) {
        const float lw = 200.f;
        D2D1_RECT_F rLive{rx - lw, btnY + 1.f, rx, btnY + btnH - 1.f};
        dc->FillRoundedRectangle(D2D1::RoundedRect(rLive, 14.f, 14.f), solid(dc, rgba(94, 231, 221, 0.14f)));
        dc->DrawRoundedRectangle(D2D1::RoundedRect(rLive, 14.f, 14.f), solid(dc, rgba(94, 231, 221, 0.45f)), 1.f);
        dc->FillEllipse(D2D1::Ellipse({rLive.left + 14.f, (rLive.top + rLive.bottom) * 0.5f}, 4.f, 4.f),
                        solid(dc, kAqua));
        drawText(dc, tr(de, L"VODKA running · Hot-Reload", L"VODKA läuft · Hot-Reload"),
                 {rLive.left + 24.f, rLive.top, rLive.right - 8.f, rLive.bottom}, 11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                 kAqua);
    }

    y += 58.f;
    dc->DrawLine({pad, y}, {w - pad, y}, solid(dc, rgba(255, 255, 255, 0.09f)), 1.f);
    y += 14.f;

    // 3. Optional Self-Update Banner.
    if (s.selfUpdateAvailable) {
        D2D1_RECT_F sb{pad, y, w - pad, y + 40.f};
        dc->FillRoundedRectangle(D2D1::RoundedRect(sb, 12.f, 12.f), solid(dc, rgba(255, 90, 163, 0.16f)));
        dc->DrawRoundedRectangle(D2D1::RoundedRect(sb, 12.f, 12.f), solid(dc, rgba(255, 90, 163, 0.5f)), 1.f);
        drawText(dc,
                 tr(de, L"New Luz Installer available: ", L"Neuer Luz Installer verfügbar: ") +
                     utf8ToWide(s.selfUpdateVersion),
                 {sb.left + 14.f, sb.top, sb.right - 175.f, sb.bottom}, 13.f, DWRITE_FONT_WEIGHT_SEMI_BOLD, kWhite);
        D2D1_RECT_F sbtn{sb.right - 160.f, sb.top + 6.f, sb.right - 10.f, sb.bottom - 6.f};
        drawPillButton(dc, sbtn, tr(de, L"Update Installer", L"Installer updaten"), true, false,
                       isHover(HitKind::SelfUpdateNow), !s.busy, 12.f);
        addHit(sbtn, HitKind::SelfUpdateNow, {}, !s.busy);
        y += 50.f;
    }

    // 4. Environment Setup Card (VODKA Runner, GTA VI Game Folder, Mods Folder).
    const float envH = 114.f;
    D2D1_RECT_F envCard{pad, y, w - pad, y + envH};
    dc->FillRoundedRectangle(D2D1::RoundedRect(envCard, 14.f, 14.f), solid(dc, kCardBg));
    dc->DrawRoundedRectangle(D2D1::RoundedRect(envCard, 14.f, 14.f), solid(dc, kCardBorder), 1.f);

    drawText(dc, tr(de, L"VODKA ENVIRONMENT", L"VODKA-UMGEBUNG"),
             {envCard.left + 16.f, envCard.top + 8.f, envCard.left + 260.f, envCard.top + 28.f}, 11.f,
             DWRITE_FONT_WEIGHT_BOLD, kPinkSoft);

    D2D1_RECT_F rRescan{envCard.right - 122.f, envCard.top + 6.f, envCard.right - 12.f, envCard.top + 28.f};
    drawPillButton(dc, rRescan, tr(de, L"Auto-Detect", L"Neu suchen"), false, false, isHover(HitKind::RescanPaths),
                   !s.busy, 11.5f);
    addHit(rRescan, HitKind::RescanPaths, {}, !s.busy);

    auto drawPathRow = [&](float ry, const std::wstring& label, const std::wstring& pathVal, bool ok, bool willCreate,
                           HitKind kind) {
        const float cy = ry + 13.f;
        const D2D1_COLOR_F dotCol = ok ? kGreen : (willCreate ? kAqua : kAmber);
        dc->FillEllipse(D2D1::Ellipse({envCard.left + 20.f, cy}, 4.2f, 4.2f), solid(dc, dotCol));
        drawText(dc, label, {envCard.left + 32.f, ry, envCard.left + 148.f, ry + 26.f}, 12.5f,
                 DWRITE_FONT_WEIGHT_SEMI_BOLD, kWhite);

        std::wstring shown = pathVal.empty() ? tr(de, L"Not found — click Change", L"Nicht gefunden — Ändern wählen")
                                             : shortenMiddle(pathVal, 74);
        if (willCreate && !pathVal.empty())
            shown += tr(de, L"  (auto-create)", L"  (wird automatisch erstellt)");
        drawText(dc, shown, {envCard.left + 150.f, ry, envCard.right - 102.f, ry + 26.f}, 12.f,
                 DWRITE_FONT_WEIGHT_NORMAL, pathVal.empty() ? kAmber : kMuted);

        D2D1_RECT_F chBtn{envCard.right - 92.f, ry + 2.f, envCard.right - 12.f, ry + 24.f};
        drawPillButton(dc, chBtn, tr(de, L"Change", L"Ändern"), false, false, isHover(kind), !s.busy, 11.5f);
        addHit(chBtn, kind, {}, !s.busy);
    };

    drawPathRow(envCard.top + 31.f, tr(de, L"VODKA Runner", L"VODKA-Runner"), s.setup.vodkaExe, s.setup.vodkaFound,
                false, HitKind::ChangeVodka);
    drawPathRow(envCard.top + 58.f, tr(de, L"GTA VI Game", L"GTA-VI-Ordner"), s.setup.gameDir, s.setup.gameFound, false,
                HitKind::ChangeGame);
    drawPathRow(envCard.top + 85.f, tr(de, L"Mods Folder", L"Mods-Ordner"), s.setup.modsDir, s.setup.modsExists,
                !s.setup.modsDir.empty() && !s.setup.modsExists, HitKind::ChangeMods);

    y += envH + 14.f;

    // 5. Components Header.
    drawText(dc, tr(de, L"LUZ COMPONENTS", L"LUZ-KOMPONENTEN"), {pad, y, pad + 260.f, y + 22.f}, 11.5f,
             DWRITE_FONT_WEIGHT_BOLD, kPinkSoft);
    if (s.catalogLoading) {
        drawText(dc, tr(de, L"Checking GitHub catalog…", L"Prüfe GitHub-Katalog …"), {w - pad - 280.f, y, w - pad, y + 22.f},
                 12.f, DWRITE_FONT_WEIGHT_NORMAL, kAqua, DWRITE_TEXT_ALIGNMENT_TRAILING);
    } else if (!s.catalogError.empty()) {
        drawText(dc, utf8ToWide(s.catalogError), {w - pad - 420.f, y, w - pad, y + 22.f}, 12.f,
                 DWRITE_FONT_WEIGHT_NORMAL, kCoral, DWRITE_TEXT_ALIGNMENT_TRAILING);
    } else if (s.catalogLoaded) {
        drawText(dc, tr(de, L"Dependencies resolved automatically", L"Abhängigkeiten werden automatisch aufgelöst"),
                 {w - pad - 380.f, y, w - pad, y + 22.f}, 11.5f, DWRITE_FONT_WEIGHT_NORMAL, kDim,
                 DWRITE_TEXT_ALIGNMENT_TRAILING);
    }
    y += 24.f;

    // 6. Component Cards (LuzHook, Luz, LuzMenu, LuzLink).
    const float footerH = 104.f;
    const float availH = std::max(220.f, h - footerH - y - 10.f);
    std::vector<const CatalogComponent*> mods;
    for (const auto& c : s.catalog.components)
        if (c.installRoot != "installer") mods.push_back(&c);

    const float gap = 10.f;
    const float cardH = mods.empty() ? 76.f : std::clamp((availH - gap * (static_cast<float>(mods.size()) - 1.f)) / static_cast<float>(mods.size()), 66.f, 84.f);

    for (const CatalogComponent* cc : mods) {
        D2D1_RECT_F cr{pad, y, w - pad, y + cardH};
        const bool selected = s.selected.count(cc->id) > 0;
        const InstalledComponent* inst = s.installed.find(cc->id);
        const ComponentRelease* rel = cc->latestRelease(s.includePrerelease);
        const bool hasUpdate = inst && rel && isNewerVersion(rel->version, inst->version);
        const auto depUsers = dependentsOf(s.catalog, cc->id, s.selected, s.includePrerelease);
        const bool lockedByDeps = selected && !depUsers.empty();
        const bool cardHover = isHover(HitKind::ToggleComponent, cc->id);

        dc->FillRoundedRectangle(D2D1::RoundedRect(cr, 14.f, 14.f),
                                 solid(dc, cardHover ? kCardBgHover : kCardBg));
        D2D1_COLOR_F border = hasUpdate ? rgba(94, 231, 221, 0.55f)
                                        : (selected ? rgba(255, 90, 163, 0.35f) : kCardBorder);
        dc->DrawRoundedRectangle(D2D1::RoundedRect(cr, 14.f, 14.f), solid(dc, border), 1.f);

        // Checkbox on the left.
        const float cy = (cr.top + cr.bottom) * 0.5f;
        D2D1_RECT_F cb{cr.left + 16.f, cy - 11.f, cr.left + 38.f, cy + 11.f};
        dc->FillRoundedRectangle(D2D1::RoundedRect(cb, 6.f, 6.f),
                                 solid(dc, selected ? (lockedByDeps ? kAqua : kPink) : rgba(255, 255, 255, 0.06f)));
        dc->DrawRoundedRectangle(D2D1::RoundedRect(cb, 6.f, 6.f),
                                 solid(dc, selected ? rgba(255, 255, 255, 0.4f) : rgba(255, 255, 255, 0.25f)), 1.2f);
        if (selected) {
            dc->DrawLine({cb.left + 5.f, cy + 0.5f}, {cb.left + 9.5f, cy + 5.f}, solid(dc, kInk), 2.2f);
            dc->DrawLine({cb.left + 9.5f, cy + 5.f}, {cb.right - 4.5f, cy - 5.f}, solid(dc, kInk), 2.2f);
        }

        // Title + Key badge + Dependency/Mode micro-tag.
        const float tx = cr.left + 52.f;
        const std::wstring nameW = utf8ToWide(cc->name);
        drawText(dc, nameW, {tx, cr.top + 8.f, tx + 130.f, cr.top + 34.f}, 16.f, DWRITE_FONT_WEIGHT_BOLD, kWhite,
                 DWRITE_TEXT_ALIGNMENT_LEADING, kFontDisplay);

        float badgeX = tx + static_cast<float>(nameW.size()) * 9.5f + 16.f;
        if (const std::wstring kb = keyBadgeFor(cc->id); !kb.empty()) {
            const float kw = std::max(32.f, static_cast<float>(kb.size()) * 8.f + 14.f);
            D2D1_RECT_F kr{badgeX, cr.top + 12.f, badgeX + kw, cr.top + 30.f};
            dc->FillRoundedRectangle(D2D1::RoundedRect(kr, 5.f, 5.f), solid(dc, rgba(255, 255, 255, 0.10f)));
            drawText(dc, kb, kr, 11.f, DWRITE_FONT_WEIGHT_BOLD, kMuted, DWRITE_TEXT_ALIGNMENT_CENTER);
            badgeX += kw + 8.f;
        }

        // Mode/dependency tag
        std::wstring tagText;
        D2D1_COLOR_F tagCol = kDim;
        if (cc->required || lockedByDeps) {
            tagText = tr(de, L"Required base", L"Pflicht-Basis");
            tagCol = kAqua;
        } else if (cc->restartRequired) {
            tagText = tr(de, L"Restart on update", L"Neustart bei Update");
            tagCol = kAmber;
        } else {
            tagText = tr(de, L"Hot-Reload  ·  Requires LuzHook", L"Hot-Reload  ·  Braucht LuzHook");
            tagCol = kDim;
        }
        drawText(dc, tagText, {badgeX, cr.top + 11.f, cr.right - 290.f, cr.top + 31.f}, 11.5f,
                 DWRITE_FONT_WEIGHT_SEMI_BOLD, tagCol);

        // Summary line
        const std::wstring sum = utf8ToWide(de && !cc->summaryDe.empty() ? cc->summaryDe : cc->summaryEn);
        drawText(dc, sum, {tx, cr.top + 34.f, cr.right - 290.f, cr.bottom - 8.f}, 12.5f, DWRITE_FONT_WEIGHT_NORMAL,
                 kMuted);

        // Right side: Version pill + Individual quick action button.
        std::wstring verBadge;
        D2D1_COLOR_F verBg, verFg;
        if (hasUpdate) {
            verBadge = utf8ToWide(inst->version) + L"  →  " + utf8ToWide(rel->version);
            verBg = rgba(94, 231, 221, 0.16f);
            verFg = kAqua;
        } else if (inst) {
            verBadge = tr(de, L"Installed  ·  ", L"Installiert  ·  ") + utf8ToWide(inst->version);
            verBg = rgba(105, 230, 160, 0.14f);
            verFg = kGreen;
        } else if (rel) {
            verBadge = L"v" + utf8ToWide(rel->version);
            verBg = rgba(255, 255, 255, 0.07f);
            verFg = kMuted;
        } else {
            verBadge = tr(de, L"No release in channel", L"Kein Release im Kanal");
            verBg = rgba(255, 194, 110, 0.14f);
            verFg = kAmber;
        }

        const bool hasQuickBtn = hasUpdate || (!inst && rel != nullptr);
        const float quickW = hasQuickBtn ? 96.f : 0.f;
        const float pillRight = cr.right - 14.f - (hasQuickBtn ? quickW + 10.f : 0.f);
        D2D1_RECT_F vr{pillRight - 168.f, cy - 13.f, pillRight, cy + 13.f};
        dc->FillRoundedRectangle(D2D1::RoundedRect(vr, 13.f, 13.f), solid(dc, verBg));
        drawText(dc, verBadge, vr, 11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, verFg, DWRITE_TEXT_ALIGNMENT_CENTER);

        // Card toggle hit target (left + middle area).
        addHit({cr.left, cr.top, hasQuickBtn ? (cr.right - quickW - 18.f) : cr.right, cr.bottom},
               HitKind::ToggleComponent, cc->id, !s.busy);

        if (hasQuickBtn) {
            D2D1_RECT_F qb{cr.right - quickW - 14.f, cy - 15.f, cr.right - 14.f, cy + 15.f};
            drawPillButton(dc, qb, hasUpdate ? tr(de, L"Update", L"Updaten") : tr(de, L"Install", L"Installieren"),
                           false, hasUpdate, isHover(HitKind::ComponentQuickAction, cc->id), !s.busy, 12.f);
            addHit(qb, HitKind::ComponentQuickAction, cc->id, !s.busy);
        }

        y += cardH + gap;
    }

    // 7. Footer Bar (progress bar, status, desktop shortcut toggle, Launch VODKA, Primary CTA).
    const float fy = h - footerH;
    dc->FillRectangle({0, fy, w, h}, solid(dc, rgba(10, 10, 22, 0.72f)));
    dc->DrawLine({0, fy}, {w, fy}, solid(dc, rgba(255, 255, 255, 0.10f)), 1.f);

    // Progress bar / Status line
    D2D1_RECT_F barBg{pad, fy + 14.f, w - pad, fy + 20.f};
    dc->FillRoundedRectangle(D2D1::RoundedRect(barBg, 3.f, 3.f), solid(dc, rgba(255, 255, 255, 0.08f)));
    if (s.busy || s.progress.fraction > 0.0f) {
        const float fw = (barBg.right - barBg.left) * std::clamp(s.progress.fraction, 0.02f, 1.0f);
        D2D1_RECT_F barFg{barBg.left, barBg.top, barBg.left + fw, barBg.bottom};
        dc->FillRoundedRectangle(D2D1::RoundedRect(barFg, 3.f, 3.f),
                                 solid(dc, s.statusIsError ? kCoral : (s.progress.fraction >= 0.99f ? kGreen : kPink)));
    }

    D2D1_COLOR_F statusCol = s.statusIsError ? kCoral : (s.statusIsSuccess ? kGreen : kMuted);
    std::wstring status = s.statusText;
    if (status.empty()) {
        if (!s.plan.error.empty()) {
            status = utf8ToWide(s.plan.error);
            statusCol = kCoral;
        } else if (!s.plan.steps.empty()) {
            status = std::to_wstring(s.plan.steps.size()) +
                     tr(de, L" action(s) ready", L" Aktion(en) bereit") +
                     (s.plan.requiresRestart && s.liveGame.running
                          ? tr(de, L"  ·  VODKA restart needed for LuzHook", L"  ·  VODKA-Neustart für LuzHook nötig")
                          : (s.liveGame.running ? tr(de, L"  ·  Live hot-reload in game", L"  ·  Live-Hot-Reload im Spiel")
                                                : L""));
        } else if (s.catalogLoaded) {
            status = tr(de, L"Everything installed is up to date.", L"Alle installierten Komponenten sind aktuell.");
            statusCol = kGreen;
        }
    }
    drawText(dc, status, {pad, fy + 25.f, w - pad, fy + 45.f}, 12.f, DWRITE_FONT_WEIGHT_SEMI_BOLD, statusCol);

    // Bottom row: Desktop shortcut checkbox (left) + Secondary & Primary buttons (right).
    const float rowY = fy + 52.f;
    const float actH = 38.f;
    D2D1_RECT_F dsBox{pad, rowY + 10.f, pad + 18.f, rowY + 28.f};
    dc->FillRoundedRectangle(D2D1::RoundedRect(dsBox, 4.f, 4.f),
                             solid(dc, s.desktopShortcut ? kAqua : rgba(255, 255, 255, 0.06f)));
    dc->DrawRoundedRectangle(D2D1::RoundedRect(dsBox, 4.f, 4.f), solid(dc, rgba(255, 255, 255, 0.25f)), 1.f);
    if (s.desktopShortcut) {
        dc->DrawLine({dsBox.left + 4.f, dsBox.top + 9.f}, {dsBox.left + 7.5f, dsBox.top + 13.f}, solid(dc, kInk), 2.f);
        dc->DrawLine({dsBox.left + 7.5f, dsBox.top + 13.f}, {dsBox.right - 3.5f, dsBox.top + 4.5f}, solid(dc, kInk), 2.f);
    }
    drawText(dc, tr(de, L"Desktop shortcut", L"Desktop-Verknüpfung"), {pad + 26.f, rowY + 4.f, pad + 210.f, rowY + 34.f},
             12.5f, DWRITE_FONT_WEIGHT_NORMAL, kMuted);
    addHit({pad, rowY + 4.f, pad + 200.f, rowY + 34.f}, HitKind::ToggleDesktopShortcut, {}, !s.busy);

    // Primary CTA
    const bool hasPlan = !s.plan.steps.empty() && s.plan.error.empty() && !s.setup.modsDir.empty();
    int upCount = 0, inCount = 0, rmCount = 0;
    for (const auto& st : s.plan.steps) {
        if (st.action == PlanAction::Update) ++upCount;
        else if (st.action == PlanAction::Install) ++inCount;
        else ++rmCount;
    }
    std::wstring primaryLabel;
    if (s.busy) {
        primaryLabel = tr(de, L"Working…", L"Wird ausgeführt …");
    } else if (!hasPlan) {
        primaryLabel = tr(de, L"Up to date ✓", L"Alles aktuell ✓");
    } else if (upCount > 0 && inCount == 0 && rmCount == 0) {
        primaryLabel = tr(de, L"Install updates (", L"Updates installieren (") + std::to_wstring(upCount) + L")";
    } else if (inCount > 0 && upCount == 0 && rmCount == 0) {
        primaryLabel = tr(de, L"Install selected (", L"Auswahl installieren (") + std::to_wstring(inCount) + L")";
    } else {
        primaryLabel = tr(de, L"Apply changes (", L"Änderungen anwenden (") + std::to_wstring(s.plan.steps.size()) + L")";
    }

    D2D1_RECT_F rPrimary{w - pad - 230.f, rowY, w - pad, rowY + actH};
    drawPillButton(dc, rPrimary, primaryLabel, true, false, isHover(HitKind::PrimaryAction), hasPlan && !s.busy, 13.5f);
    addHit(rPrimary, HitKind::PrimaryAction, {}, hasPlan && !s.busy);

    // Secondary CTA: Return to Game (if running) or Launch GTA VI (VODKA)
    const bool canLaunch = s.liveGame.running || (s.setup.vodkaFound && s.setup.gameFound) || !s.setup.americasLauncherExe.empty();
    const std::wstring launchLabel =
        s.liveGame.running ? tr(de, L"Return to Game", L"Zurück ins Spiel") : tr(de, L"Launch GTA VI (VODKA)", L"GTA VI starten (VODKA)");
    D2D1_RECT_F rLaunch{rPrimary.left - 196.f, rowY, rPrimary.left - 12.f, rowY + actH};
    drawPillButton(dc, rLaunch, launchLabel, false, true, isHover(HitKind::LaunchOrReturn), canLaunch && !s.busy, 12.5f);
    addHit(rLaunch, HitKind::LaunchOrReturn, {}, canLaunch && !s.busy);

    // 8. Modal Dialogs (if active).
    if (s.modal != ModalKind::None) {
        dc->FillRectangle({0, 0, w, h}, solid(dc, rgba(6, 7, 16, 0.76f)));
        const float mw = 540.f, mh = 248.f;
        D2D1_RECT_F mr{(w - mw) * 0.5f, (h - mh) * 0.5f, (w + mw) * 0.5f, (h + mh) * 0.5f};
        dc->FillRoundedRectangle(D2D1::RoundedRect(mr, 18.f, 18.f), solid(dc, rgba(22, 19, 44, 0.98f)));
        dc->DrawRoundedRectangle(D2D1::RoundedRect(mr, 18.f, 18.f), solid(dc, rgba(255, 90, 163, 0.55f)), 1.4f);

        if (s.modal == ModalKind::HookRestartConfirm) {
            drawText(dc, tr(de, L"LuzHook update requires restarting GTA VI", L"LuzHook-Update erfordert Spiel-Neustart"),
                     {mr.left + 24.f, mr.top + 20.f, mr.right - 24.f, mr.top + 52.f}, 18.f, DWRITE_FONT_WEIGHT_BOLD,
                     kWhite, DWRITE_TEXT_ALIGNMENT_LEADING, kFontDisplay);
            drawText(
                dc,
                tr(de,
                   L"LuzHook.dll is currently loaded by VODKA and cannot be replaced while running. Choose whether to "
                   L"close VODKA cleanly, apply the update and relaunch automatically with your exact launch settings, "
                   L"or stage it to apply automatically the next time you exit the game.",
                   L"LuzHook.dll ist aktuell von VODKA geladen und kann im laufenden Spiel nicht ersetzt werden. Du "
                   L"kannst VODKA sauber beenden, updaten und mit exakt denselben Startparametern automatisch neu "
                   L"starten — oder das Update vormerken, sodass es beim nächsten Beenden automatisch eingespielt wird."),
                {mr.left + 24.f, mr.top + 58.f, mr.right - 24.f, mr.top + 148.f}, 13.f, DWRITE_FONT_WEIGHT_NORMAL,
                kMuted, DWRITE_TEXT_ALIGNMENT_LEADING, kFontUi, false);

            D2D1_RECT_F b1{mr.left + 24.f, mr.bottom - 94.f, mr.right - 24.f, mr.bottom - 58.f};
            drawPillButton(dc, b1, tr(de, L"Close game, update & relaunch automatically", L"Spiel beenden, updaten & automatisch neu starten"),
                           true, false, isHover(HitKind::ModalRestartNow), true, 13.f);
            hits.push_back({b1, HitKind::ModalRestartNow, {}, true});

            D2D1_RECT_F b2{mr.left + 24.f, mr.bottom - 48.f, mr.right - 154.f, mr.bottom - 14.f};
            drawPillButton(dc, b2, tr(de, L"Apply automatically when game closes", L"Beim nächsten Spielende anwenden"),
                           false, true, isHover(HitKind::ModalApplyOnExit), true, 12.5f);
            hits.push_back({b2, HitKind::ModalApplyOnExit, {}, true});

            D2D1_RECT_F b3{mr.right - 142.f, mr.bottom - 48.f, mr.right - 24.f, mr.bottom - 14.f};
            drawPillButton(dc, b3, tr(de, L"Cancel", L"Abbrechen"), false, false, isHover(HitKind::ModalCancel), true,
                           12.5f);
            hits.push_back({b3, HitKind::ModalCancel, {}, true});
        } else if (s.modal == ModalKind::UninstallDependentsConfirm) {
            drawText(dc, tr(de, L"Remove required base component?", L"Pflicht-Komponente entfernen?"),
                     {mr.left + 24.f, mr.top + 22.f, mr.right - 24.f, mr.top + 54.f}, 18.f, DWRITE_FONT_WEIGHT_BOLD,
                     kAmber, DWRITE_TEXT_ALIGNMENT_LEADING, kFontDisplay);
            std::wstring depsList;
            for (size_t i = 0; i < s.modalDependentNames.size(); ++i) {
                if (i) depsList += L", ";
                depsList += utf8ToWide(s.modalDependentNames[i]);
            }
            drawText(dc,
                     tr(de, L"The following plugins depend on LuzHook and will also be deselected / removed:\n\n",
                        L"Folgende Plugins hängen von LuzHook ab und werden ebenfalls abgewählt / entfernt:\n\n") +
                         depsList,
                     {mr.left + 24.f, mr.top + 62.f, mr.right - 24.f, mr.top + 162.f}, 13.5f, DWRITE_FONT_WEIGHT_NORMAL,
                     kWhite, DWRITE_TEXT_ALIGNMENT_LEADING, kFontUi, false);

            D2D1_RECT_F b1{mr.left + 24.f, mr.bottom - 52.f, mr.right - 160.f, mr.bottom - 16.f};
            drawPillButton(dc, b1, tr(de, L"Deselect all dependent plugins too", L"Zusammen mit Plugins abwählen"), true,
                           false, isHover(HitKind::ModalConfirmRemove), true, 13.f);
            hits.push_back({b1, HitKind::ModalConfirmRemove, {}, true});

            D2D1_RECT_F b2{mr.right - 148.f, mr.bottom - 52.f, mr.right - 24.f, mr.bottom - 16.f};
            drawPillButton(dc, b2, tr(de, L"Cancel", L"Abbrechen"), false, false, isHover(HitKind::ModalCancel), true,
                           12.5f);
            hits.push_back({b2, HitKind::ModalCancel, {}, true});
        }
    }
}

}  // namespace luz::inst::ui
