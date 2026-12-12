#include "ui/kit.h"
#include "core/manifest.h"
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace luz::ui {
void Appearance::load(const std::wstring &file) {
    auto get = [&](const char *key, const char *def) { return iniGet(file, std::string("ui.") + key, def); };
    design = get("design", "auto");
    transparency = std::clamp(atoi(get("transparency", "20").c_str()), 0, 45);
    blur = std::clamp(atoi(get("blur", "45").c_str()), 0, 100);
    neon = std::clamp(atoi(get("neon", "65").c_str()), 0, 100);
    animate = get("animations", "1") == "1";
    reduced = get("reduced", "0") == "1";
    banner = get("banner", "1") == "1";
    sound = get("sound", "0") == "1";
}
Sky Appearance::sky() const {
    if (design == "dawn") return Sky::Dawn;
    if (design == "day") return Sky::Day;
    if (design == "dusk") return Sky::Dusk;
    if (design == "night") return Sky::Night;
    return design == "auto" ? skyAt(feed().hour) : Sky::Sunset;
}

namespace {
// A short, quiet two-note cue. Own the wave device so unloading never interrupts another app's sound.
struct Chime {
    HWAVEOUT device{};
    WAVEHDR header{};
    short samples[3600]{};
    void close() {
        if (!device) return;
        waveOutReset(device);
        waveOutUnprepareHeader(device, &header, sizeof(header));
        waveOutClose(device);
        device = nullptr;
    }
    void play(Tone tone) {
        if (device && !(header.dwFlags & WHDR_DONE)) return;
        close();
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 1, 24000, 48000, 2, 16, 0};
        if (waveOutOpen(&device, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;
        const double f = tone == Tone::Error ? 330 : tone == Tone::Warning ? 440 : 660;
        for (int i = 0; i < 3600; ++i) {
            double t = i / 24000., env = std::min(t * 180, 1.) * std::exp(-t * 32);
            samples[i] =
                static_cast<short>(1450 * env * (std::sin(6.283185 * f * t) + 0.4 * std::sin(9.424778 * f * t)));
        }
        header = {};
        header.lpData = reinterpret_cast<char *>(samples);
        header.dwBufferLength = sizeof(samples);
        if (waveOutPrepareHeader(device, &header, sizeof(header)) || waveOutWrite(device, &header, sizeof(header)))
            close();
    }
};
Chime sound;
constexpr double duration = 3.2;
bool same(const Entry &a, const Entry &b) {
    return a.icon == b.icon && a.tone == b.tone && !wcscmp(a.source, b.source) && !wcscmp(a.message, b.message);
}
std::vector<Entry> readSince(unsigned &seq) {
    auto &f = feed();
    std::vector<Entry> entries;
    AcquireSRWLockShared(&f.lock);
    const auto last = f.serial;
    if (seq != last) {
        const auto n = std::min(last - seq, Feed::capacity);
        ReleaseSRWLockShared(&f.lock);
        entries.reserve(n);
        AcquireSRWLockShared(&f.lock);
        for (auto i = last - n; i < last; ++i) {
            const auto &e = f.entries[i % Feed::capacity];
            if (e.seq == i + 1) entries.push_back(e);
        }
        seq = last;
    }
    ReleaseSRWLockShared(&f.lock);
    return entries;
}
} // namespace

std::vector<Message> Notices::history() {
    unsigned seq = 0;
    std::vector<Message> out;
    for (const auto &e : readSince(seq)) {
        auto it = std::find_if(out.begin(), out.end(),
                               [&](const Message &m) { return e.stamp - m.data.stamp < 3200 && same(e, m.data); });
        int count = 1;
        if (it != out.end()) {
            count += it->count;
            out.erase(it);
        }
        out.insert(out.begin(), Message{e, count});
    }
    return out;
}
void Notices::start(bool manager) {
    if (started_) return;
    started_ = true;
    manager_ = manager;
    auto &f = feed();
    InterlockedIncrement(manager ? &f.managers : &f.menus);
    AcquireSRWLockShared(&f.lock);
    seen_ = f.serial;
    ReleaseSRWLockShared(&f.lock);
}
void Notices::stop() {
    if (!started_) return;
    started_ = false;
    auto &f = feed();
    InterlockedDecrement(manager_ ? &f.managers : &f.menus);
    InterlockedCompareExchange(&f.card, 0, manager_ ? 1 : 2);
    sound.close();
}
void Notices::tick(double t, bool open, const Appearance &look) {
    auto &f = feed();
    const LONG id = manager_ ? 1 : 2;
    if (open)
        InterlockedExchange(&f.card, id);
    else
        InterlockedCompareExchange(&f.card, 0, id);
    bool owner = manager_ || !f.managers;
    if (!owner || f.card) shown_.clear();
    std::erase_if(shown_, [&](const Message &m) { return t - m.start >= duration; });
    for (auto &e : readSince(seen_)) {
        if (!owner || !e.popup || f.card) continue;
        Message next{e, 1, t};
        auto it = std::find_if(shown_.begin(), shown_.end(), [&](const Message &m) { return same(m.data, e); });
        if (it != shown_.end()) {
            next.count += it->count;
            next.y = it->y;
            shown_.erase(it);
        } else if (look.sound)
            sound.play(e.tone);
        shown_.insert(shown_.begin(), next);
        if (shown_.size() > 4) shown_.pop_back();
    }
    if (owner && shown_.empty()) InterlockedExchange(&f.reservedHeight, 0);
}
void Notices::paint(Kit &kit, Gfx &g, float w, double t, float hide, float offset) {
    if (!manager_ && feed().managers) return;
    float s = kit.scale(), y = kMargin * s + offset;
    for (auto &m : shown_) {
        if (m.y < 0 || !kit.look.motion())
            m.y = y;
        else
            m.y = approach(m.y, y, t - last_, 22);
        y += kit.toast(g, w, m.y, t, m, hide) + 12 * s;
    }
    InterlockedExchange(&feed().reservedHeight, static_cast<LONG>(y / s));
    last_ = t;
}

float Kit::toast(Gfx &g, float w, float y, double t, const Message &m, float hide) {
    const float s = s_;
    const auto &e = m.data;
    const double age = t - m.start;
    const float left = clamp01(1 - age / duration);
    float a = look.animate ? clamp01(age / 0.18) * clamp01((duration - age) / 0.38) : 1;
    const float slide = look.motion() ? (1 - easeOut(clamp01(age / 0.32))) * 48 * s : 0;
    Font title = heading(24, s), body = font(kUi, 23 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    title.maxWidth = 430 * s;
    body.wrap = true;
    body.maxWidth = 540 * s;
    body.maxHeight = 100 * s;
    const auto metrics = size(g, e.message, body);
    const float bw = std::max({380 * s, metrics.width + 112 * s, size(g, e.source, title).width + 208 * s});
    const float bh = 72 * s + metrics.height, x = w - kMargin * s - bw + slide;
    auto *dc = g.dc;
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), a * (1 - hide)),
                  nullptr);
    noticeFrame(dc, brush_.Get(), {x, y, x + bw, y + bh}, s, e.tone);
    const auto col = toneColor(e.tone);
    textMid(g, e.source, title, x + 80 * s, y + 32 * s, col);
    icon(g, e.icon, x + bw - 36 * s, y + 32 * s, 25 * s, col);
    if (m.count > 1) textMid(g, L"×" + std::to_wstring(m.count), title, x + bw - 62 * s, y + 32 * s, white(), 2);
    text(g, e.message, body, x + 80 * s, y + 46 * s, white());
    dc->FillRoundedRectangle(
        D2D1::RoundedRect({x + 18 * s, y + bh - 5 * s, x + 18 * s + (bw - 36 * s) * left, y + bh - 2 * s}, s, s),
        solid(col));
    dc->PopLayer();
    return bh;
}

void Kit::welcome(Gfx &g, float w, double age, const std::wstring &title, const std::wstring &info,
                  const std::wstring &keys, bool warning) {
    const float s = s_, k = look.motion() ? easeOut(clamp01(age / 0.48)) : 1;
    const float x = w - (kMargin + 660) * s + (1 - k) * 56 * s, y = kMargin * s;
    auto *dc = g.dc;
    float opacity = look.animate ? clamp01(age / 0.26) * clamp01((5 - age) / 0.45) : 1;
    dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                         D2D1::IdentityMatrix(), opacity),
                  nullptr);
    auto box = D2D1::RoundedRect({x, y, x + 660 * s, y + 206 * s}, 24 * s, 24 * s);
    card_->SetStartPoint({0, y});
    card_->SetEndPoint({0, y + 1180 * s});
    dc->FillRoundedRectangle(box, card_.Get());
    glow_->SetCenter({x + 530 * s, y + 78 * s});
    glow_->SetRadiusX(216 * s);
    glow_->SetRadiusY(110 * s);
    dc->PushAxisAlignedClip({x, y, x + 660 * s, y + 118 * s}, D2D1_ANTIALIAS_MODE_ALIASED);
    dc->FillRoundedRectangle(box, glow_.Get());
    if (horizon_) dc->DrawBitmap(horizon_.Get(), D2D1::RectF(x + 180 * s, y, x + 878 * s, y + 118 * s));
    dc->PopAxisAlignedClip();
    dc->DrawRoundedRectangle(box, solid(white(0.25f)), 1.5f * s);
    logo_.draw(dc, x + 21 * s, y - 1 * s, look.motion() ? ignite(age) : 1, 1);
    textMid(g, title, heading(29, s), x + 174 * s, y + 45 * s, white());
    textMid(g, info, font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD), x + 175 * s, y + 82 * s,
            warning ? amber() : green());
    separator(g, x + 28 * s, x + 632 * s, y + 118 * s);
    auto f = heading(25, s);
    f.maxWidth = 593 * s;
    textMid(g, keys, f, x + 330 * s, y + 157 * s, white(), 1);
    underline_->SetStartPoint({x + 26 * s, 0});
    underline_->SetEndPoint({x + 634 * s, 0});
    dc->FillRoundedRectangle(
        D2D1::RoundedRect({x + 26 * s, y + 196 * s, x + (26 + 608 * clamp01(1 - age / 5)) * s, y + 200 * s}, 2 * s,
                          2 * s),
        underline_.Get());
    dc->PopLayer();
}
} // namespace luz::ui
