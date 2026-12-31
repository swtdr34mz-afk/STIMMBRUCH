/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
#include "Scope.h"
#include <cmath>

namespace stimm
{
namespace
{
constexpr float FAR_ = 1.0e9f;
const char *const NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
struct Rgb { float r, g, b; };
inline Rgb mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline float unit(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline juce::uint8 byte(float x) { return (juce::uint8)(x <= 0 ? 0 : x >= 1 ? 255 : x * 255.0f + 0.5f); }
inline void over(juce::PixelARGB &p, Rgb c, float a) { const float k = 1 - a, f = 1 / 255.0f; p.setARGB(255, byte(p.getRed() * f * k + c.r * a), byte(p.getGreen() * f * k + c.g * a), byte(p.getBlue() * f * k + c.b * a)); }
inline void add(juce::PixelARGB &p, Rgb c, float a) { const float f = 1 / 255.0f; p.setARGB(255, byte(p.getRed() * f + c.r * a), byte(p.getGreen() * f + c.g * a), byte(p.getBlue() * f + c.b * a)); }
inline float hash(juce::int64 i) { auto x = (juce::uint32)(i * 2654435761u); x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x >> 8) / 16777216.0f; }

/* what a round bar of metal mirrors: a tall cold window up on the left, a lantern low on the right, the dark room between */
Rgb metal(float x, float y, Rgb tint)
{
    const float z = std::sqrt(std::max(0.0f, 1 - x * x - y * y));
    const float key = std::max(0.0f, -0.42f * x - 0.78f * y + 0.46f * z), low = std::max(0.0f, 0.55f * x + 0.76f * y + 0.18f * z), up = std::max(0.0f, z);
    const float k = std::pow(key, 5.0f), l = low * low * low;
    const float body = 0.20f + 0.42f * up * up + 0.62f * std::pow(key, 2.0f) + 0.55f * l;
    return {tint.r * body + 0.80f * k + 0.16f * l, tint.g * body + 0.74f * k + 0.05f * l, tint.b * body + 0.60f * k};
}
const Rgb GOLD{1.0f, 0.66f, 0.25f}, COLD{0.46f, 0.80f, 0.90f}, HOT{1.0f, 0.86f, 0.58f}, EMBER{1.0f, 0.50f, 0.13f};
const Rgb HARM[voice::numHarm] = {{0.96f, 0.62f, 0.48f}, {0.80f, 0.86f, 0.90f}, {0.86f, 0.46f, 0.27f}, {0.93f, 0.84f, 0.60f}};     /* rose gold, platinum, copper, pale gold */

void text(juce::Graphics &g, const juce::Typeface::Ptr &t, float h, const juce::String &s, float x, float y, juce::Colour c, float align = 0)       /* y: the middle of the capitals */
{
    if (t == nullptr) return;
    const juce::Font f(juce::FontOptions(t).withHeight(h)); juce::GlyphArrangement ga; ga.addLineOfText(f, s, 0, 0);
    const auto b = ga.getBoundingBox(0, -1, true); g.setColour(c); ga.draw(g, juce::AffineTransform::translation(x - b.getX() - b.getWidth() * align, y + f.getAscent() * 0.35f));
}
} // namespace

/* ------------------------------------------------------------------------------------- the time --- */
bool Scope::advance(const voice::Engine &e, double dt, bool awake)
{
    eng = &e; run += dt;
    const uint32_t at = e.dotAt.load(std::memory_order_acquire);
    if (at != seen) { lastNew = run; if (seen == 0 || (double)at - head > 400 || (double)at < head - 60) head = at; seen = at; }
    const bool moving = awake && run - lastNew < 0.16 && at > 0;
    if (moving) { head += dt * 1000; head += ((double)at - 14 - head) * std::min(1.0, dt * 3.0); head = std::min(head, (double)at); }
    const float want = moving ? e.look_.sung.load() : 0.0f, k = 1 - std::exp(-(float)dt * 9);
    if (want > 0) {
        const float n = e.look_.note.load(); note = n; lastNote = n; glow += (1 - glow) * k * 1.6f;
        if (run - centsAt > 0.07) { const float c = 100 * (want - e.look_.vib.load() - n); cents = std::abs(c - cents) > 60 ? c : cents + 0.55f * (c - cents); centsAt = run; }
        vib = e.look_.vib.load();
        const float reach = spanTo * 0.24f, t = e.look_.tuned.load();
        if (!found) { found = true; mid = midTo = std::round(n); }
        if (t > midTo + reach) midTo = t - reach * 0.6f; else if (t < midTo - reach) midTo = t + reach * 0.6f;
    } else { glow *= 1 - k * 0.45f; note = -1; }
    mid += (midTo - mid) * (1 - std::exp(-(float)dt * 3.2f)); span_ += (spanTo - span_) * (1 - std::exp(-(float)dt * 12)); secs += (secsTo - secs) * (1 - std::exp(-(float)dt * 12));
    const bool still = !moving && glow < 0.01f && std::abs(mid - midTo) < 0.002f && std::abs(span_ - spanTo) < 0.002f && std::abs(secs - secsTo) < 0.002f;
    const bool quiet = !any && want <= 0 && glow < 0.01f && std::abs(mid - midTo) < 0.002f && std::abs(span_ - spanTo) < 0.002f;
    if ((still || quiet) && !dirty) return false;
    dirty = false; return true;
}
void Scope::zoom(float notes, float time) { spanTo = juce::jlimit(2.0f, 38.0f, spanTo * std::pow(0.84f, notes)); secsTo = juce::jlimit(0.8f, 7.6f, secsTo * std::pow(0.84f, time)); dirty = true; }
int Scope::noteAt(float y01) const { return (int)std::lround(mid + (0.5f - y01) * span_ / 0.92f); }

/* the engine's milliseconds as points on the glass. A column holds whole milliseconds, always the same ones: nothing flickers while it moves */
void Scope::collect(int w, int h)
{
    const float u = (float)h / H, x0 = KEYS * u, x1 = (float)w - SIDE * u, perMs = (x1 - x0) / (secs * 1000);
    const int bin = std::max(1, (int)std::floor(0.95f / perMs)); const auto N = (juce::int64)voice::Engine::numDots;
    const auto newest = (juce::int64)head; auto from = newest - (juce::int64)(secs * 1000) - 4 * bin; from = std::max<juce::int64>({from, (juce::int64)seen - N + 64, 0}); from -= from % bin;
    sung.clear(); gold.clear(); hair.clear(); for (auto &t : harm) t.clear();
    any = false; bool was = false, wasH[voice::numHarm] = {}; float lastS = 0, lastT = 0, lev = 0;
    for (juce::int64 b = from; b < newest; b += bin) {
        float s = 0, t = 0, l = 0, v[voice::numHarm] = {}; int n = 0, nh[voice::numHarm] = {};
        for (juce::int64 q = b; q < std::min(b + bin, newest); q++) {
            const auto &d = eng->dots[(size_t)(q & (N - 1))]; const float a = d.sung.load(std::memory_order_relaxed); if (a <= 0) continue;
            s += a; t += d.tuned.load(std::memory_order_relaxed); l += d.level.load(std::memory_order_relaxed); n++;
            for (int i = 0; i < voice::numHarm; i++) { const float z = d.harm[i].load(std::memory_order_relaxed); if (z > 0) { v[i] += z; nh[i]++; } }
        }
        if (n == 0) { was = false; for (auto &z : wasH) z = false; continue; }
        s /= (float)n; t /= (float)n; l /= (float)n; any = true;
        const float x = x1 - (float)(head - ((double)b + bin * 0.5)) * perMs, age = (float)(head - (double)b) * 0.001f, heat = std::exp(-age / 0.22f);
        lev += (unit((20 * std::log10(std::max(1.0e-6f, l)) + 46) / 34) - lev) * (was ? 0.10f : 1.0f);
        const bool join = was && std::abs(s - lastS) < 3.0f;
        const auto push = [&](Trace &tr, float y, float width, bool pen) { tr.x.push_back(x); tr.y.push_back(yOf(y, h)); tr.w.push_back(width); tr.heat.push_back(heat); tr.pen.push_back(pen ? 1 : 0); };
        push(sung, s, 1, join);
        /* gold is laid on by hand: thicker where the voice is louder, never quite even */
        const double tm = (double)b * 0.001; const float hand = 1 + 0.16f * (hash((juce::int64)(tm * 7)) * (float)(1 - (tm * 7 - std::floor(tm * 7))) + hash((juce::int64)(tm * 7) + 1) * (float)(tm * 7 - std::floor(tm * 7)) - 0.5f);
        push(gold, t, u * (0.022f + 0.020f * lev) * hand, was && std::abs(t - lastT) < 14);
        for (int i = 0; i < voice::numHarm; i++) { if (nh[i]) push(harm[i], v[i] / (float)nh[i], u * (0.012f + 0.009f * lev) * hand, wasH[i]); wasH[i] = nh[i] > 0; }
        /* the further off, the more it splinters: hair cracks away from the note */
        const juce::int64 cell = b / 70; const float off = s - t;
        if (join && b / 70 != (b - bin) / 70 && std::abs(off) > 0.10f && hash(cell * 3 + 1) < 0.35f + std::abs(off)) {
            const float dir = off > 0 ? -1.0f : 1.0f, len = u * std::min(0.36f, 0.05f + 0.34f * std::abs(off)) * (0.5f + hash(cell * 5)); float hx = x, hy = yOf(s, h), a = (hash(cell * 7) - 0.5f) * 1.9f;
            for (int k = 0; k <= 4; k++) { hair.x.push_back(hx); hair.y.push_back(hy); hair.w.push_back(1 - 0.22f * (float)k); hair.heat.push_back(0.35f + 0.5f * hash(cell * 9)); hair.pen.push_back(k > 0 ? 1 : 0); a += (hash(cell * 11 + k) - 0.5f) * 1.3f; hx += std::sin(a) * len * 0.25f; hy += dir * std::cos(a) * len * 0.25f; }
        }
        was = true; lastS = s; lastT = t;
    }
    /* a bar of metal has no trembling skin: the line is drawn through its neighbours (a leap to another note stays a leap) */
    const auto calm = [&](Trace &tr, int times) { for (int k = 0; k < times; k++) { std::vector<float> &a = soft_; a = tr.y; for (size_t i = 1; i + 1 < a.size(); i++) if (tr.pen[i] && tr.pen[i + 1] && std::abs(a[i] - a[i - 1]) < 0.10f * u && std::abs(a[i + 1] - a[i]) < 0.10f * u) tr.y[i] = 0.25f * a[i - 1] + 0.5f * a[i] + 0.25f * a[i + 1]; } };
    const int often = std::max(2, juce::roundToInt(0.05f * u)); calm(gold, often); for (auto &z : harm) calm(z, often); calm(sung, 1);
}

/* every pixel near a line learns how far it is from it and in which direction; then it is shaded, once */
template <class Shade> void Scope::stroke(juce::Image::BitmapData &d, const Trace &t, float widen, float dx, float dy, int x0, int x1, Shade &&shade)
{
    const int w = d.width, h = d.height; touched.clear();
    for (size_t i = 0; i < t.x.size(); i++) {
        const bool pen = t.pen[i] != 0 && i > 0; const size_t j = pen ? i - 1 : i;
        const float ax = t.x[j] + dx, ay = t.y[j] + dy, bx = t.x[i] + dx, by = t.y[i] + dy, wa = t.w[j] + widen, wb = t.w[i] + widen, r = std::max(wa, wb) + 1;
        const int px0 = std::max(x0, (int)std::floor(std::min(ax, bx) - r)), px1 = std::min(x1 - 1, (int)std::ceil(std::max(ax, bx) + r)), py0 = std::max(0, (int)std::floor(std::min(ay, by) - r)), py1 = std::min(h - 1, (int)std::ceil(std::max(ay, by) + r));
        const float ex = bx - ax, ey = by - ay, l2 = ex * ex + ey * ey;
        for (int y = py0; y <= py1; y++) for (int x = px0; x <= px1; x++) {
            const float qx = (float)x + 0.5f - ax, qy = (float)y + 0.5f - ay, k = l2 > 1.0e-6f ? unit((qx * ex + qy * ey) / l2) : 0.0f, vx = qx - k * ex, vy = qy - k * ey, ww = wa + (wb - wa) * k, dd = std::sqrt(vx * vx + vy * vy) / ww;
            if (dd > 1 + 1 / ww) continue;
            const size_t at = (size_t)(y * w + x); if (dist[at] == FAR_) touched.push_back((int)at);
            if (dd < dist[at]) { dist[at] = dd; nx[at] = vx / ww; ny[at] = vy / ww; hot[at] = t.heat[j] + (t.heat[i] - t.heat[j]) * k; }
        }
    }
    for (int at : touched) { const auto q = (size_t)at; shade(*(juce::PixelARGB *)d.getPixelPointer(at % w, at / w), dist[q], nx[q], ny[q], hot[q]); dist[q] = FAR_; }
}

/* ----------------------------------------------------------------------------------- the ground --- */
void Scope::ground(int w, int h)
{
    baseW = w; baseH = h; base = juce::Image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(base); g.fillAll(juce::Colour(0xff04080a)); const float u = (float)h / H, W_ = (float)w, H_ = (float)h;
    if (tile.isValid()) { g.setOpacity(0.62f); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(tile, juce::Rectangle<float>(0, 0, W_, H_), juce::RectanglePlacement::fillDestination); g.setOpacity(1); }
    /* it lies deep under its rim: the edges in shadow, more so above and on the left, where the light comes from */
    const auto edge = [&](float x0, float y0, float x1, float y1, float a) { g.setGradientFill({juce::Colours::black.withAlpha(a), x0, y0, juce::Colours::black.withAlpha(0.0f), x1, y1, false}); g.fillRect(0.0f, 0.0f, W_, H_); };
    edge(0, 0, 0, 0.55f * u, 0.70f); edge(0, 0, 0.30f * u, 0, 0.55f); edge(0, H_, 0, H_ - 0.35f * u, 0.45f); edge(W_, 0, W_ - 0.25f * u, 0, 0.40f);
    /* the side for the note: a little darker, with a groove before it */
    const float sx = W_ - SIDE * u; g.setGradientFill({juce::Colours::black.withAlpha(0.10f), sx, 0, juce::Colours::black.withAlpha(0.42f), W_, 0, false}); g.fillRect(sx, 0.0f, W_ - sx, H_);
}
void Scope::lanes(juce::Graphics &g, float u, int w, int h)
{
    const float x0 = KEYS * u, x1 = (float)w - SIDE * u, step = yOf(0, h) - yOf(1, h); const int lo = noteAt(1) - 1, hi = noteAt(0) + 1;
    const auto &sc = voice::kScales[juce::jlimit(0, (int)voice::numScales - 1, scale)];
    const auto inScale = [&](float p) { const float rel = std::fmod(p - (float)key + 1200, 12.0f); for (int i = 0; i < sc.n; i++) if (std::abs(sc.at[i] - rel) < 0.01f) return !((mute >> ((int)std::floor(p + 0.01f) % 12)) & 1u); return false; };
    const auto groove = [&](float p, bool root) {
        const float y = yOf(p, h), t = std::max(0.7f, 0.0085f * u); if (y < -2 || y > (float)h + 2) return;
        g.setColour(juce::Colours::black.withAlpha(0.60f)); g.fillRect(x0, y - t, x1 - x0, t * 1.4f);
        g.setGradientFill({(root ? juce::Colour(0xffffb665) : juce::Colour(0xffa8c6cc)).withAlpha(root ? 0.30f : 0.15f), x0, 0, (root ? juce::Colour(0xffffb665) : juce::Colour(0xffa8c6cc)).withAlpha(root ? 0.20f : 0.09f), x1, 0, false}); g.fillRect(x0, y + t * 0.4f, x1 - x0, t);
    };
    /* the note it is on now glows in its groove */
    if (lastNote > 0 && glow > 0.01f) { const float y = yOf(lastNote, h), r = std::max(step * 0.5f, 0.10f * u); for (int s : {-1, 1}) { g.setGradientFill({juce::Colour(0xffff9a35).withAlpha(0.15f * glow), 0, y, juce::Colour(0xffff9a35).withAlpha(0.0f), 0, y + (float)s * r, false}); g.fillRect(x0, s < 0 ? y - r : y, x1 - x0, r); } }
    for (int n = lo; n <= hi; n++) for (float q : {0.0f, 0.5f}) if (inScale((float)n + q)) groove((float)n + q, q == 0.0f && ((n - key) % 12 + 12) % 12 == 0);
    /* close up: ten cents a line */
    if (step > 0.52f * u) { const float a = unit((step / u - 0.52f) / 0.5f); for (int n = lo * 10; n <= hi * 10; n++) if (n % 10) { const float y = yOf((float)n * 0.1f, h); g.setColour(juce::Colour(0xff9fc0c6).withAlpha(a * (n % 5 ? 0.035f : 0.07f))); g.fillRect(x0, y, x1 - x0, std::max(0.6f, 0.006f * u)); } }
    /* the keys: glazed like the panel's knobs, the white ones a shade lighter */
    const float kw = x0 - 0.035f * u;
    for (int n = lo; n <= hi; n++) {
        const int pc = (n % 12 + 12) % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10, off = ((mute >> pc) & 1u) != 0, on = lastNote > 0 && std::abs(lastNote - (float)n) < 0.3f, used = inScale((float)n) || (inScale((float)n + 0.5f) && !off);
        const float gap = std::max(0.5f, 0.007f * u), y = yOf((float)n, h) - step * 0.5f + gap, hh = step - 2 * gap; const juce::Rectangle<float> r(0, y, kw, hh); const float c = std::min(0.05f * u, hh * 0.3f);
        juce::Path key_; key_.addRoundedRectangle(-c, y, kw + c, hh, c); const auto body = black ? juce::Colour(0xff0a1013) : juce::Colour(0xff1c272b);
        g.setGradientFill({body.brighter(0.12f), 0, y, body.darker(0.35f), 0, y + hh, false}); g.fillPath(key_);
        g.setColour(juce::Colours::white.withAlpha(black ? 0.05f : 0.10f)); g.fillRect(0.0f, y, kw - c, std::max(0.6f, 0.008f * u));
        if (on && glow > 0.01f) { g.setGradientFill({juce::Colour(0xffffa640).withAlpha(0.75f * glow), kw, 0, juce::Colour(0xffff8a20).withAlpha(0.10f * glow), 0, 0, false}); g.fillPath(key_); }
        const float th = juce::jlimit(0.0f, 0.205f * u, hh * 1.02f); if (th < 0.115f * u && pc != key) continue; if (r.getCentreY() > (float)h - 0.26f * u) continue;     /* (the glass has a cut corner there) */
        text(g, fonts.bold, std::max(th, 0.15f * u), juce::String(NAMES[pc]) + juce::String(n / 12 - 1), kw * 0.52f, r.getCentreY(), on && glow > 0.3f ? juce::Colour(0xff1a0f04) : off ? juce::Colour(0xff6b4a3a) : used ? juce::Colour(0xffd3d6d2) : juce::Colour(0xff566066), 0.5f);
        if (off) { g.setColour(juce::Colour(0xffa65a35)); g.fillRect(kw * 0.18f, r.getCentreY() - 0.006f * u, kw * 0.68f, std::max(0.8f, 0.012f * u)); }
    }
    g.setGradientFill({juce::Colours::black.withAlpha(0.55f), kw, 0, juce::Colours::black.withAlpha(0.0f), kw + 0.12f * u, 0, false}); g.fillRect(kw, 0.0f, 0.12f * u, (float)h);
}
void Scope::readout(juce::Graphics &g, float u, int w, int)
{
    const float x0 = (float)w - SIDE * u, cx = x0 + SIDE * u * 0.5f, a = 0.20f + 0.80f * unit(glow * 1.4f);
    g.setColour(juce::Colours::black.withAlpha(0.7f)); g.fillRect(x0 - 0.010f * u, 0.0f, 0.016f * u, H * u); g.setColour(juce::Colour(0xff9fb6ba).withAlpha(0.14f)); g.fillRect(x0 + 0.006f * u, 0.0f, 0.008f * u, H * u);
    if (lastNote > 0) {
        const bool quarter = std::abs(lastNote - std::round(lastNote)) > 0.2f; const int n = (int)std::floor(lastNote + 0.01f), pc = (n % 12 + 12) % 12; const juce::String nm = juce::String(NAMES[pc]).substring(0, 1), ac = quarter ? "+" : juce::String(NAMES[pc]).substring(1);
        const auto col = juce::Colour(0xffffc069).withAlpha(a); const float y = 0.62f * u;
        text(g, fonts.bold, 1.06f * u, nm, cx - 0.05f * u, y, juce::Colours::black.withAlpha(0.6f * a), 0.72f); text(g, fonts.bold, 1.06f * u, nm, cx - 0.06f * u, y - 0.012f * u, col, 0.72f);
        if (ac.isNotEmpty()) text(g, fonts.bold, 0.46f * u, ac, cx + 0.20f * u, y - 0.20f * u, col);
        text(g, fonts.bold, 0.40f * u, juce::String(n / 12 - 1), cx + 0.22f * u, y + 0.22f * u, col.withMultipliedAlpha(0.75f));
        /* how far off, to the tenth of a cent */
        const juce::String c = (cents >= 0 ? "+" : juce::String::fromUTF8("\xe2\x88\x92")) + juce::String(std::abs(cents), 1);
        text(g, fonts.semi, 0.30f * u, c, cx + 0.19f * u, 1.255f * u, juce::Colour(0xffa9dbe6).withAlpha(a), 1.0f); text(g, fonts.semi, 0.175f * u, "CENT", cx + 0.27f * u, 1.262f * u, juce::Colour(0xff7f979c).withAlpha(a));
    } else { text(g, fonts.semi, 0.205f * u, "SING", cx, 0.62f * u, juce::Colour(0xff8a9ea2).withAlpha(0.75f), 0.5f); }
    /* and as a needle, fifty cents to each side */
    const float y = 1.50f * u, r = 0.70f * u; g.setColour(juce::Colour(0xff9fb6ba).withAlpha(0.20f)); g.fillRect(cx - r, y, 2 * r, std::max(0.7f, 0.010f * u));
    for (int i = -5; i <= 5; i++) { const float hh = (i % 5 == 0 ? 0.060f : 0.032f) * u; g.setColour(juce::Colour(0xff9fb6ba).withAlpha(i == 0 ? 0.65f : 0.30f)); g.fillRect(cx + r * (float)i / 5 - 0.005f * u, y - hh, std::max(0.7f, 0.010f * u), 2 * hh); }
    if (glow > 0.02f) { const float x = cx + r * juce::jlimit(-1.0f, 1.0f, cents / 50); for (int i = 4; i > 0; i--) { g.setColour(juce::Colour(0xff8fdcec).withAlpha(0.07f * glow)); g.fillRoundedRectangle(x - 0.012f * u * (float)(i + 1), y - 0.075f * u - 0.01f * u * (float)i, 0.024f * u * (float)(i + 1), 0.15f * u + 0.02f * u * (float)i, 0.012f * u * (float)(i + 1)); } g.setColour(juce::Colour(0xffd4f4fa).withAlpha(glow)); g.fillRoundedRectangle(x - 0.012f * u, y - 0.075f * u, 0.024f * u, 0.15f * u, 0.012f * u); }
}

/* ---------------------------------------------------------------------------------- the picture --- */
void Scope::render(juce::Image &im)
{
    const int w = im.getWidth(), h = im.getHeight(); const float u = (float)h / H; if (eng == nullptr || w < 40 || h < 20) return;
    if (!base.isValid() || baseW != w || baseH != h) ground(w, h);
    if ((int)dist.size() != w * h) { dist.assign((size_t)(w * h), FAR_); nx.assign(dist.size(), 0); ny = nx; hot = nx; }
    { const juce::Image::BitmapData s(base, juce::Image::BitmapData::readOnly); juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < h; y++) std::memcpy(d.getLinePointer(y), s.getLinePointer(y), (size_t)(w * d.pixelStride)); }
    collect(w, h);
    const int x0 = (int)(KEYS * u), x1 = (int)((float)w - SIDE * u) - 1;
    { juce::Graphics g(im); lanes(g, u, w, h); }
    {
        juce::Image::BitmapData d(im, juce::Image::BitmapData::readWrite);
        const auto left = [&](float x) { return unit((x - (float)x0) / (0.9f * u)); };     /* old lines sink into the dark on the left */
        (void)left;
        /* between what was sung and what comes out: a breath of warm light */
        for (size_t i = 0; i < sung.x.size() && i < gold.x.size(); i++) {
            const int x = (int)sung.x[i]; if (x < x0 || x > x1) continue; const float a = std::min(sung.y[i], gold.y[i]), b = std::max(sung.y[i], gold.y[i]), len = b - a; if (len < 1.5f || len > 3 * u) continue; const bool down = gold.y[i] > sung.y[i];
            for (int y = std::max(0, (int)a); y <= std::min(h - 1, (int)b); y++) { const float t = unit(((float)y + 0.5f - a) / len), k = down ? t : 1 - t; add(*(juce::PixelARGB *)d.getPixelPointer(x, y), EMBER, 0.13f * k * k); }
        }
        /* the fracture: cold light from below, two bright edges, a black depth */
        const float core = std::max(0.42f, 0.0085f * u), rim = std::max(0.75f, 0.013f * u);
        stroke(d, sung, 0.105f * u, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float, float, float) { const float k = std::max(0.0f, 1 - r); add(p, COLD, 0.17f * k * k); });
        stroke(d, hair, 0.011f * u - 0.5f, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float, float, float a) { over(p, COLD, unit((1 - r) * 1.6f) * 0.55f * a); });
        const float cw = 1 + core + rim;
        stroke(d, sung, core + rim, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float, float y, float) { const float q = r * cw, in = unit(core + 0.5f - q), out = unit(cw - q); over(p, {0.004f, 0.010f, 0.012f}, in * 0.85f); const float l = out * (1 - in * 0.85f); over(p, mix(COLD, {0.90f, 0.98f, 1.0f}, 0.35f - 0.35f * y), 0.90f * l); });
        /* the harmony: other metals, thinner */
        for (int i = 0; i < voice::numHarm; i++) if (!harm[i].x.empty()) {
            stroke(d, harm[i], 0.020f * u, 0.004f * u, 0.014f * u, x0, x1, [&](juce::PixelARGB &p, float r, float, float, float) { const float k = std::max(0.0f, 1 - r); over(p, {0, 0, 0}, 0.55f * k); });
            stroke(d, harm[i], 0, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float a, float b, float heat) { const float ww = 0.016f * u; over(p, mix(metal(a, b, HARM[i]), HOT, 0.5f * heat * heat), unit((1 - r) * ww + 0.5f)); });
        }
        /* the gold: its shadow, itself, and white hot where it has just been poured */
        stroke(d, gold, 0.034f * u, 0.006f * u, 0.020f * u, x0, x1, [&](juce::PixelARGB &p, float r, float, float, float) { const float k = std::max(0.0f, 1 - r); over(p, {0, 0, 0}, 0.72f * k * (2 - k)); });
        stroke(d, gold, 0, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float a, float b, float heat) { const float ww = 0.036f * u, f = heat * heat * (3 - 2 * heat); over(p, mix(metal(a, b, GOLD), mix({1.0f, 0.74f, 0.34f}, {1.0f, 0.95f, 0.80f}, unit(1.25f - r)), 0.92f * f), unit((1 - r) * ww + 0.5f)); });
        /* its light on the glaze */
        Trace tip; for (size_t i = 0; i < gold.x.size(); i++) if (gold.heat[i] > 0.03f) { tip.x.push_back(gold.x[i]); tip.y.push_back(gold.y[i]); tip.w.push_back(0.02f * u); tip.heat.push_back(gold.heat[i]); tip.pen.push_back(tip.x.size() > 1 ? gold.pen[i] : 0); }
        stroke(d, tip, 0.30f * u, 0, 0, x0, x1, [&](juce::PixelARGB &p, float r, float, float, float heat) { const float k = std::max(0.0f, 1 - r); add(p, EMBER, 0.55f * heat * k * k * k); });
    }
    juce::Graphics g(im);
    { const float a0 = (float)x0; g.setGradientFill({juce::Colours::black.withAlpha(0.55f), a0, 0, juce::Colours::black.withAlpha(0.0f), a0 + 0.55f * u, 0, false}); g.fillRect(a0, 0.0f, 0.55f * u, (float)h); }
    readout(g, u, w, h);
    /* the glass in front of all that: a soft tall window, far off to the left */
    juce::Path p; p.startNewSubPath(1.0f * u, 0); p.lineTo(3.3f * u, 0); p.lineTo(2.1f * u, (float)h); p.lineTo(-0.2f * u, (float)h); p.closeSubPath();
    g.setGradientFill({juce::Colours::white.withAlpha(0.034f), 1.6f * u, 0, juce::Colours::white.withAlpha(0.0f), 1.0f * u, (float)h * 0.9f, false}); g.fillPath(p);
}
} // namespace stimm
