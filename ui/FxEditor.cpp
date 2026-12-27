/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (D4WN COLLECTION) */
#include "FxEditor.h"
#include "BinaryData.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include "Texts.h"
#include "WindowMath.h"
#include "WindowSize.h"

namespace
{
const juce::Colour INK(0xffd9d8d2), DIM(0xff9b9b97), GREY(0xff9ea3a8);
constexpr float CAP_H = 0.235f;                                                         /* letter height, units */
constexpr float SWEEP = 0.75f * fx::PI;                                                /* the knob: -135 .. +135 degrees */

/* a finished picture as the window likes it: Windows draws in software (SwtdPicture.h), the others with their own kind */
juce::Image asDrawn(const juce::Image &im)
{
#if JUCE_WINDOWS
    return swtd::soft(im);
#else
    return juce::NativeImageType().convert(im);
#endif
}
juce::Image softImage(int w, int h) { return juce::Image(juce::Image::ARGB, juce::jmax(1, w), juce::jmax(1, h), true, juce::SoftwareImageType()); }
void textAt(juce::Graphics &g, const juce::Font &f, const juce::String &t, float cx, float cy, float maxW, juce::Colour c)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, t, 0, 0);
    auto b = ga.getBoundingBox(0, -1, true);
    const float w = juce::jmax(1.0f, b.getWidth()), k = juce::jmin(1.0f, maxW / w);
    g.setColour(c);
    ga.draw(g, juce::AffineTransform::translation(-b.getX() - w * 0.5f, f.getAscent() * 0.35f).scaled(k, 1.0f).translated(cx, cy));
}
float pixelScale(juce::Graphics &g) { return juce::jlimit(0.25f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); }
juce::Typeface::Ptr face(const char *name)
{
    int n = 0;
    auto *d = BinaryData::getNamedResource(name, n);
    return juce::Typeface::createSystemTypefaceFor(d, (size_t)n);
}
} // namespace

fx::Fonts::Fonts() : medium(face("ChakraPetchMedium_ttf")), semi(face("ChakraPetchSemiBold_ttf")), bold(face("ChakraPetchBold_ttf")) {}
juce::Image fx::resource(const char *name)
{
    int n = 0;
    if (auto *d = BinaryData::getNamedResource(name, n)) return juce::ImageFileFormat::loadFrom(d, (size_t)n).convertedToFormat(juce::Image::ARGB);
    return {};
}
juce::Image fx::fit(const juce::Image &src, int w, int h)
{
    const int W = src.getWidth(), H = src.getHeight(); w = juce::jmax(1, w); h = juce::jmax(1, h);
    auto out = softImage(w, h);
    if (W < 1 || H < 1) return out;
    const auto s = src.convertedToFormat(juce::Image::ARGB);
    if (w >= W || h >= H) { juce::Graphics g(out); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(s, juce::Rectangle<float>(0, 0, (float)w, (float)h), juce::RectanglePlacement::stretchToFit); return out; }
    /* across, then down; every pixel counts by how much of it is covered */
    const auto weights = [](int from, int to) { std::vector<std::pair<int, std::vector<float>>> v((size_t)to); const double k = (double)from / to; for (int i = 0; i < to; i++) { const double a = i * k, b = a + k; auto &q = v[(size_t)i]; q.first = (int)a; for (int j = (int)a; j < juce::jmin(from, (int)std::ceil(b - 1e-9)); j++) q.second.push_back((float)((juce::jmin(b, j + 1.0) - juce::jmax(a, (double)j)) / k)); } return v; };
    const auto wx = weights(W, w), wy = weights(H, h);
    std::vector<float> mid((size_t)(w * H * 4));
    { const juce::Image::BitmapData d(s, juce::Image::BitmapData::readOnly);
      for (int y = 0; y < H; y++) { const auto *p = d.getLinePointer(y); float *o = &mid[(size_t)(y * w * 4)]; for (int x = 0; x < w; x++, o += 4) { const auto &q = wx[(size_t)x]; const auto *a = p + q.first * d.pixelStride; float t[4] = {}; for (float f : q.second) { for (int j = 0; j < 4; j++) t[j] += f * (float)a[j]; a += d.pixelStride; } for (int j = 0; j < 4; j++) o[j] = t[j]; } } }
    juce::Image::BitmapData d(out, juce::Image::BitmapData::readWrite); std::vector<float> line((size_t)(w * 4));
    for (int y = 0; y < h; y++) {
        const auto &q = wy[(size_t)y]; std::fill(line.begin(), line.end(), 0.0f);
        for (size_t k = 0; k < q.second.size(); k++) { const float f = q.second[k], *a = &mid[((size_t)q.first + k) * (size_t)(w * 4)]; for (int i = 0; i < w * 4; i++) line[(size_t)i] += f * a[i]; }
        auto *p = d.getLinePointer(y); for (int i = 0; i < w * 4; i++) p[i] = (juce::uint8)(line[(size_t)i] + 0.5f);
    }
    return out;
}
FxPictures::FxPictures() : tag(fx::resource("tag_png")) {}
const juce::Image &FxPictures::of(int which, bool pro)
{
    auto &im = (which ? light : panel)[pro ? 1 : 0];
    if (im.isNull()) im = fx::resource(which ? (pro ? "light_pro_jpg" : "light_easy_jpg") : (pro ? "panel_pro_jpg" : "panel_easy_jpg"));
    return im;
}
const juce::Image &FxPictures::knob(int size)
{
    if (body.isNull()) body = fx::resource("knob_png");
    if (bodies.size() > 8) bodies.clear();          /* (a window being pulled: the old sizes are of no use) */
    auto &im = bodies[size]; if (im.isNull()) im = asDrawn(fx::fit(body, size, size));
    return im;
}
const juce::Image &FxPictures::line(int f, int size)
{
    if (lines.isNull()) lines = fx::resource("lines_png");
    if (sizes.size() > 8) sizes.clear();
    auto &v = sizes[size]; if (v.empty()) v.resize(FRAMES);
    auto &im = v[(size_t)f]; const int q = lines.getWidth() / 12;
    if (im.isNull()) im = asDrawn(fx::fit(lines.getClippedImage({f % 12 * q, f / 12 * q, q, q}).createCopy(), size, size));
    return im;
}
/* light added to what is there, as light adds: squared, summed, and the root of it */
static inline juce::uint8 lit(int base, int light, float k) { return (juce::uint8)std::sqrt(juce::jmin(65025.0f, (float)(base * base) + k * (float)(light * light))); }

/* ================================================================================ the knob === */
FxKnob::FxKnob(FxEditor &e, int p, juce::String l, float radius, float ly)
    : index(p), label(std::move(l)), ed(e), prm(e.proc.param(p)), R(radius), labelY(ly) { setTitle(label); setRepaintsOnMouseActivity(false); }

/* (a wheel's move closes its gesture a moment later; gone before that - PRO pressed, window closed - it closes here) */
FxKnob::~FxKnob() { swtd::gestureEnd(prm); }

void FxKnob::place(float unit, float cx, float cy, float labelW)
{
    u = unit;
    const float half = juce::jmax(fx::Layout::ring(R) + 0.30f, labelW * 0.5f), v2 = juce::jmax(fx::Layout::ring(R) + 0.30f, -labelY + 0.2f);
    /* symmetrical round the centre, so the centre is simply the middle */
    setBounds(juce::Rectangle<float>(2 * half * u, 2 * v2 * u).withCentre({(cx + 7.5f) * u, (4.1f - cy) * u}).getSmallestIntegerContainer());
    lightFor = -1;
}
bool FxKnob::hitTest(int x, int y) { return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < R * 1.25f * u; }

void FxKnob::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const auto &spec = ed.proc.spec.params[(size_t)index];
    const float px = pixelScale(g), x = juce::jlimit(0.0f, 1.0f, v);
    ed.makePanel(px);
    /* the light guides: lit up to the value, from the middle for a control with plus and minus */
    const int n = index == ed.proc.spec.big ? 41 : 25;
    const bool both = spec.min < 0 && std::abs(spec.min + spec.max) < 0.01f;
    const float reach = fx::Layout::ring(R) + 0.26f; const int s = juce::roundToInt(2 * reach * u * px);
    if (!light.isValid() || (!ed.pulled() && (x != lightFor || s != lightSize))) {
        lightFor = x; lightSize = s; float on[41];
        for (int i = 0; i < n; i++) { const float t = (float)i / (n - 1), at = x * (n - 1) - (float)i; on[i] = both ? (i == n / 2 ? 1.0f : x >= 0.5f ? (t > 0.5f ? juce::jlimit(0.0f, 1.0f, at + 1) : 0.0f) : (t < 0.5f ? juce::jlimit(0.0f, 1.0f, 1 - at) : 0.0f)) : i == 0 ? 1.0f : juce::jlimit(0.0f, 1.0f, at + 1); on[i] *= on[i] * on[i]; }
        auto im = softImage(s, s);
        {
            const auto mid = (getPosition().toFloat() + c) * px; const int ox = juce::roundToInt(mid.x - (float)s * 0.5f), oy = juce::roundToInt(mid.y - (float)s * 0.5f);
            const juce::Image::BitmapData base(ed.bg, juce::Image::BitmapData::readOnly), li(ed.glow, juce::Image::BitmapData::readOnly); juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < s; y++) for (int q = 0; q < s; q++) {
                const int bx = q + ox, by = y + oy; if (bx < 0 || by < 0 || bx >= base.width || by >= base.height) continue;
                const float dx = ((float)q + 0.5f) / (float)s * 2 - 1, dy = ((float)y + 0.5f) / (float)s * 2 - 1, rad = std::hypot(dx, dy); if (rad >= 1) continue;
                const float a = juce::jlimit(0.0f, (float)(n - 1), (std::atan2(dx, -dy) / SWEEP + 1) * 0.5f * (n - 1)); const int i = juce::jmin(n - 2, (int)a); const float f = juce::jlimit(0.0f, 1.0f, (a - (float)i - 0.5f) * 6 + 0.5f), here = rad * reach, in = juce::jlimit(0.0f, 1.0f, juce::jmin(here - R * 1.27f + 0.02f, fx::Layout::ring(R) + 0.02f - here) * 60);
                /* (a guide is lit or not; the light round it runs out softly) */
                float wide = 0, sum = 0; for (int j = -2; j <= 3; j++) { const float d = 1 - std::abs(a - (float)(i + j)) / 2.4f; if (d > 0) { wide += d * on[juce::jlimit(0, n - 1, i + j)]; sum += d; } }
                float k = (wide / sum + in * (on[i] + f * (on[i + 1] - on[i]) - wide / sum)) * juce::jlimit(0.0f, 1.0f, (1 - rad) * 9);
                const auto &p = *(const juce::PixelARGB *)base.getPixelPointer(bx, by), &e = *(const juce::PixelARGB *)li.getPixelPointer(bx, by); const float al = juce::jlimit(0.0f, 1.0f, (1 - rad) * 14);
                juce::PixelARGB o; o.setARGB(255, lit(p.getRed(), e.getRed(), k), lit(p.getGreen(), e.getGreen(), k * k), lit(p.getBlue(), e.getBlue(), k * k)); o.multiplyAlpha(al); *(juce::PixelARGB *)d.getPixelPointer(q, y) = o;
            }
        }
        light = asDrawn(im);
    }
    { const auto o = ((getPosition().toFloat() + c) * px - juce::Point<float>((float)s, (float)s) * 0.5f); const juce::Point<float> at((float)juce::roundToInt(o.x) / px - (float)getX(), (float)juce::roundToInt(o.y) / px - (float)getY()); g.drawImage(light, juce::Rectangle<float>((float)s / px, (float)s / px).withPosition(at)); }
    /* the knob: the glaze keeps its light whatever way it is turned, the line of gold was lit in 96 positions */
    const float side = 2.2f / 0.74f * R * u; const int f = juce::jlimit(0, FxPictures::FRAMES - 1, juce::roundToInt(x * (FxPictures::FRAMES - 1)));
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    const int want = juce::roundToInt(side * px); if (!ed.pulled() || knobSize == 0) knobSize = want;
    g.drawImage(ed.pics->knob(knobSize), juce::Rectangle<float>(side, side).withCentre(c));
    { const float turn = SWEEP * (2 * (float)f / (FxPictures::FRAMES - 1) - 1), ls = side * 0.76f / (2.2f / 0.74f), lr = 0.508f * R * u; const int lp = juce::jmax(8, juce::roundToInt(ls * (float)knobSize / side));
      g.drawImage(ed.pics->line(f, lp), juce::Rectangle<float>(ls, ls).withCentre(c.translated(lr * std::sin(turn), -lr * std::cos(turn)))); }
    /* every cap has lived its own life: hair-thin scratches and a polished spot where the thumb goes, turning with it */
    {
        juce::Graphics::ScopedSaveState keep(g); const float r = 0.80f * R * u; juce::Path cap; cap.addEllipse(juce::Rectangle<float>(2 * r, 2 * r).withCentre(c)); g.reduceClipRegion(cap);
        g.addTransform(juce::AffineTransform::rotation(-SWEEP + 2 * SWEEP * (float)f / (FxPictures::FRAMES - 1)).translated(c)); juce::Random q(977 * (index + 3));
        const float ta = q.nextFloat() * 6.28f, tr = r * (0.35f + 0.3f * q.nextFloat()), ts = r * (0.35f + 0.2f * q.nextFloat()); const juce::Point<float> th(tr * std::cos(ta), tr * std::sin(ta));
        g.setGradientFill({juce::Colours::white.withAlpha(0.030f + 0.030f * q.nextFloat()), th, juce::Colours::transparentWhite, th.translated(ts, 0), true}); g.fillEllipse(juce::Rectangle<float>(2 * ts, 2 * ts).withCentre(th));
        for (int i = 0, m = 5 + q.nextInt(5); i < m; i++) { const float a = q.nextFloat() * 6.28f, d = r * (0.15f + 0.78f * std::sqrt(q.nextFloat())), l = r * (0.08f + 0.30f * q.nextFloat()), w = a + 1.2f + 0.8f * q.nextFloat(); const juce::Point<float> s0(d * std::cos(a), d * std::sin(a)); juce::Path p; p.startNewSubPath(s0); p.quadraticTo(s0.x + 0.5f * l * std::cos(w) + 0.06f * l, s0.y + 0.5f * l * std::sin(w), s0.x + l * std::cos(w + 0.2f), s0.y + l * std::sin(w + 0.2f)); g.setColour(juce::Colours::white.withAlpha(0.05f + 0.13f * q.nextFloat())); g.strokePath(p, juce::PathStrokeType(juce::jmax(0.35f, 0.006f * u))); }
    }
    /* the name, printed; its value while it is in the hand */
    const auto font = fx::Fonts::of(ed.pics->fonts.bold, CAP_H * u * (index == ed.proc.spec.big ? 1.30f : 1.0f)); const auto t = showValue ? prm->getCurrentValueAsText() : label;
    textAt(g, font, t, c.x, c.y - labelY * u - 0.8f, (float)getWidth(), juce::Colours::black.withAlpha(0.75f));
    textAt(g, font, t, c.x, c.y - labelY * u, (float)getWidth(), showValue ? ed.accent.interpolatedWith(juce::Colours::white, 0.25f) : INK);
}
void FxKnob::poll(double now)
{
    const float x = prm->getValue();
    const bool sv = now < shownUntil || open;
    if (x != v || sv != showValue) { v = x; showValue = sv; repaint(); }
}
void FxKnob::set(float x)
{
    x = juce::jlimit(0.0f, 1.0f, x);
    if (prm->isDiscrete()) x = prm->convertTo0to1(prm->convertFrom0to1(x));
    if (x != prm->getValue()) prm->setValueNotifyingHost(x);
    shownUntil = juce::Time::getMillisecondCounterHiRes() * 0.001 + 1.1;
}
void FxKnob::mouseDown(const juce::MouseEvent &e)
{
    if (swtd::MidiLearn::showMenu(*this, e, prm)) return;
    if (e.mods.isCommandDown() || e.mods.isCtrlDown()) return;      /* (typing a value: ValueEntry) */
    open = true;
    startV = prm->getValue();
    lastY = e.position.y - e.position.x;
    swtd::gestureBegin(prm);
}
void FxKnob::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    const float at = e.position.y - e.position.x;
    startV = juce::jlimit(0.0f, 1.0f, startV + (lastY - at) / (e.mods.isShiftDown() ? 1400.0f : 260.0f));
    lastY = at;
    set(startV);
}
void FxKnob::mouseUp(const juce::MouseEvent &)
{
    if (!open) return;
    open = false;
    swtd::gestureEnd(prm);
}
void FxKnob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu() || e.mods.isCommandDown()) return;
    swtd::gestureBegin(prm);
    set(prm->getDefaultValue());
    startV = prm->getValue();
    swtd::gestureEnd(prm);
}
void FxKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (prm->isDiscrete()) {
        const int k = swtd::wheelSteps(this, w), n = prm->getNumSteps();
        if (k == 0) return;
        swtd::gestureTouch(this, prm);
        set(prm->getValue() + (float)k / (float)juce::jmax(1, n - 1));
        return;
    }
    if (w.isInertial) return;
    swtd::gestureTouch(this, prm);
    set(prm->getValue() + (w.isSmooth ? w.deltaY * 0.25f : (w.deltaY > 0 ? 0.02f : -0.02f)));
}

/* ============================================================================= the display === */
FxWindow::FxWindow(FxEditor &e) : ed(e)
{
    setTitle("Display");
    scope.fonts = {ed.pics->fonts.semi, ed.pics->fonts.bold}; scope.tile = fx::resource("tile_jpg");
}
juce::Path FxWindow::glass() const
{
    const auto r = getLocalBounds().toFloat();
    juce::Path p; const float u = r.getHeight() / stimm::Scope::H, tl = 0.10f * u, tr = 0.32f * u, bl = 0.32f * u, br = 0.10f * u;   /* the rim's cut corners */
    p.startNewSubPath(r.getX() + tl, r.getY()); p.lineTo(r.getRight() - tr, r.getY()); p.lineTo(r.getRight(), r.getY() + tr); p.lineTo(r.getRight(), r.getBottom() - br); p.lineTo(r.getRight() - br, r.getBottom()); p.lineTo(r.getX() + bl, r.getBottom()); p.lineTo(r.getX(), r.getBottom() - bl); p.lineTo(r.getX(), r.getY() + tl); p.closeSubPath();
    return p;
}
bool FxWindow::hitTest(int x, int y) { return glass().contains((float)x, (float)y); }
juce::RangedAudioParameter *FxWindow::noteAt(juce::Point<float> p) const
{
    const float u = (float)getHeight() / stimm::Scope::H; if (p.x > stimm::Scope::KEYS * u) return nullptr;
    return ed.proc.param(stimm::NOTE + ((scope.noteAt(p.y / (float)juce::jmax(1, getHeight())) % 12) + 12) % 12);
}
void FxWindow::mouseMove(const juce::MouseEvent &e) { setMouseCursor(noteAt(e.position) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void FxWindow::mouseDown(const juce::MouseEvent &e)
{
    auto *p = noteAt(e.position); if (!p || swtd::MidiLearn::showMenu(*this, e, p)) return;
    swtd::gestureBegin(p); p->setValueNotifyingHost(p->getValue() > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(p); scope.touch();
}
void FxWindow::mouseDoubleClick(const juce::MouseEvent &e) { if (noteAt(e.position)) mouseDown(e); }     /* (two quick clicks are two clicks) */
void FxWindow::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const float d = std::abs(w.deltaY) >= std::abs(w.deltaX) ? w.deltaY : w.deltaX, k = w.isSmooth ? d * 4 : d > 0 ? 1.0f : d < 0 ? -1.0f : 0.0f; if (w.isInertial) return;
    if (e.mods.isShiftDown() || std::abs(w.deltaX) > std::abs(w.deltaY)) scope.zoom(0, k); else scope.zoom(k, 0);
}
bool FxWindow::tick(double now, bool force)
{
    const double dt = juce::jlimit(0.0, 0.2, now - last);
    last = now;
    auto &c = ed.core(); unsigned mute = 0; for (int i = 0; i < 12; i++) if (ed.proc.param(stimm::NOTE + i)->getValue() > 0.5f) mute |= 1u << i;
    const int key = c.e.useKey, scale = c.e.useScale; if (key != scope.key || scale != scope.scale || mute != scope.mute) { scope.key = key; scope.scale = scale; scope.mute = mute; scope.touch(); }
    if (!scope.advance(c.e, dt, ed.idle <= 12) && !force) return false;
    fresh = false;
    repaint();
    return true;
}
void FxWindow::paint(juce::Graphics &g)
{
    const float px = pixelScale(g); int w = juce::jlimit(100, 2400, juce::roundToInt((float)getWidth() * px)), h = juce::roundToInt((float)w * (float)getHeight() / (float)juce::jmax(1, getWidth()));
    if (ed.pulled() && frame.isValid()) { w = frame.getWidth(); h = frame.getHeight(); }
    if (!fresh || frame.getWidth() != w || frame.getHeight() != h) {
        if (frame.getWidth() != w || frame.getHeight() != h) frame = softImage(w, h);
        scope.render(frame); fresh = true;
        shown = asDrawn(frame);
    }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.setFillType(juce::FillType(shown, juce::AffineTransform::scale((float)getWidth() / (float)w, (float)getHeight() / (float)h)));
    g.fillPath(glass());
}

/* =============================================================== the small windows in the plate === */
FxPick::FxPick(FxEditor &e, int p, juce::String c, bool small) : index(p), caption(std::move(c)), chip(small), ed(e), prm(e.proc.param(p)), two(p == stimm::MODE)
{ setTitle(caption); setMouseCursor(juce::MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity(false); }
void FxPick::poll()
{
    juce::String t = prm->getCurrentValueAsText();
    if (index == stimm::KEY || index == stimm::SCALE) {        /* AUTO: what was found */
        auto &c = ed.core(); const bool autoKey = ed.proc.param(stimm::KEY)->getValue() < 0.01f && c.e.useScale != voice::CHROMATIC;
        if (index == stimm::KEY && autoKey) t = "AUTO " + juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}[c.e.useKey];
        if (index == stimm::SCALE && autoKey) t = voice::kScales[c.e.useScale].name;
    }
    if (chip) t = t.replace("OCTAVE", "OCT");
    if (t != shown) { shown = t; repaint(); }
}
void FxPick::paint(juce::Graphics &g)
{
    const auto r = getLocalBounds().toFloat(); const float h = r.getHeight(); const int now = juce::roundToInt(prm->convertFrom0to1(prm->getValue()));
    if (two) {      /* a lit key slides under the one that counts */
        const auto half = r.withWidth(r.getWidth() * 0.5f).translated(now ? r.getWidth() * 0.5f : 0, 0).reduced(h * 0.09f);
        for (int i = 3; i > 0; i--) { g.setColour(ed.accent.withAlpha(0.09f)); g.fillRoundedRectangle(half.expanded((float)i * h * 0.025f), h * 0.5f); }
        juce::ColourGradient l(ed.accent.interpolatedWith(juce::Colours::white, 0.30f), half.getCentreX(), half.getCentreY(), ed.accent.withMultipliedBrightness(0.45f).withMultipliedSaturation(1.1f), half.getX() - h * 0.2f, half.getCentreY(), true); l.addColour(0.6, ed.accent.withMultipliedBrightness(0.93f)); g.setGradientFill(l); g.fillRoundedRectangle(half, half.getHeight() * 0.5f);
        g.setGradientFill({juce::Colours::white.withAlpha(0.38f), 0, half.getY(), juce::Colours::white.withAlpha(0.0f), 0, half.getY() + h * 0.30f, false}); g.fillRoundedRectangle(half.reduced(h * 0.14f, h * 0.04f).withHeight(h * 0.28f), h * 0.14f);
        for (int i = 0; i < 2; i++) textAt(g, fx::Fonts::of(ed.pics->fonts.bold, h * 0.62f), i ? "LIVE" : "STUDIO", r.getWidth() * (i ? 0.75f : 0.25f), r.getCentreY(), r.getWidth() * 0.42f, i == now ? juce::Colour(0xff120c05) : over == i ? ed.accent : GREY);
        return;
    }
    const bool off = now == 0 && index != stimm::KEY && index != stimm::SCALE;
    if (chip) {     /* on the display's glass: the voices of the harmony, each with its metal */
        static const juce::uint32 metal[] = {0xfff39e7a, 0xffccdbe6, 0xffdb7545, 0xffedd699}; const auto m = juce::Colour(metal[(index - stimm::V1) & 3]); const auto b = r.reduced(h * 0.06f); const float c = h * 0.28f;
        g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(b, c); g.setColour((off ? juce::Colour(0xff9fb6ba) : m).withAlpha(over >= 0 ? 0.75f : off ? 0.22f : 0.55f)); g.drawRoundedRectangle(b, c, juce::jmax(0.8f, h * 0.045f));
        if (off) { const float s = h * 0.13f, q = juce::jmax(0.9f, h * 0.055f); g.setColour((over >= 0 ? ed.accent : GREY).withAlpha(over >= 0 ? 1.0f : 0.55f)); g.fillRect(r.getCentreX() - s, r.getCentreY() - q * 0.5f, 2 * s, q); g.fillRect(r.getCentreX() - q * 0.5f, r.getCentreY() - s, q, 2 * s); }
        else textAt(g, fx::Fonts::of(ed.pics->fonts.bold, h * 0.60f), shown, r.getCentreX(), r.getCentreY(), r.getWidth() - h * 0.45f, over >= 0 ? m.interpolatedWith(juce::Colours::white, 0.4f) : m);
        return;
    }
    const auto cf = fx::Fonts::of(ed.pics->fonts.semi, h * 0.50f); juce::GlyphArrangement ga; ga.addLineOfText(cf, caption, 0, 0); const float cw = ga.getBoundingBox(0, -1, true).getWidth(), pad = h * 0.55f, x0 = pad + cw + h * 0.30f, room = r.getWidth() - x0 - h * 0.95f;
    textAt(g, cf, caption, pad + cw * 0.5f, r.getCentreY(), cw + 1, juce::Colour(0xff7d8a8c));
    textAt(g, fx::Fonts::of(ed.pics->fonts.bold, h * 0.68f), shown, x0 + room * 0.5f, r.getCentreY(), room, over >= 0 ? ed.accent : off ? GREY : INK);
    const float ax = r.getRight() - h * 0.62f, s = h * 0.13f; juce::Path a; a.startNewSubPath(ax - s, r.getCentreY() - s * 0.55f); a.lineTo(ax, r.getCentreY() + s * 0.55f); a.lineTo(ax + s, r.getCentreY() - s * 0.55f); g.setColour(over >= 0 ? ed.accent : GREY.withAlpha(0.7f)); g.strokePath(a, juce::PathStrokeType(h * 0.07f));
}
void FxPick::set(int c)
{
    const float v = prm->convertTo0to1((float)c); if (std::abs(v - prm->getValue()) < 1.0e-4f) return;
    swtd::gestureBegin(prm); prm->setValueNotifyingHost(v); swtd::gestureEnd(prm); poll(); repaint();
}
void FxPick::mouseMove(const juce::MouseEvent &e) { const int o = two ? at(e.position.x) : 0; if (o != over) { over = o; repaint(); } }
void FxPick::mouseExit(const juce::MouseEvent &) { over = -1; repaint(); }
void FxPick::mouseDown(const juce::MouseEvent &e) { down = !swtd::MidiLearn::showMenu(*this, e, prm); }
void FxPick::mouseUp(const juce::MouseEvent &e)
{
    if (!down || !contains(e.getPosition()) || e.mods.isPopupMenu()) return; down = false;
    if (two) { set(at(e.position.x)); return; }
    juce::PopupMenu m; m.setLookAndFeel(&ed.menus()); const int now = juce::roundToInt(prm->convertFrom0to1(prm->getValue())), n = prm->getNumSteps();
    for (int i = 0; i < n; i++) { if (index == stimm::SCALE && (i == 3 || i == 9 || i == 12)) m.addSeparator(); m.addItem(1 + i, prm->getText(prm->convertTo0to1((float)i), 64), true, i == now); }
    juce::Component::SafePointer<FxPick> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withItemThatMustBeVisible(1 + now), [self](int r) { if (self && r > 0) self->set(r - 1); });
}
void FxPick::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int k = swtd::wheelSteps(this, w); if (k == 0) return; const int n = prm->getNumSteps();
    swtd::gestureTouch(this, prm); prm->setValueNotifyingHost(prm->convertTo0to1((float)juce::jlimit(0, n - 1, juce::roundToInt(prm->convertFrom0to1(prm->getValue())) - (index >= stimm::V1 && index <= stimm::V4 ? -k : k)))); poll(); repaint();
}

/* ========================================================================== the small parts === */
struct FxEditor::Pill : juce::Component {
    FxEditor &ed; bool over = false;
    explicit Pill(FxEditor &e) : ed(e) { setTitle("PRO"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.5f);
        const bool on = ed.proc.uiPro;
        const float w = r.getHeight() * 0.08f;
        if (on) {       /* a glass key lit from inside: brightest in the middle, deeper at its edge, its light on the rim round it */
            const float h = r.getHeight(); for (int i = 3; i > 0; i--) { g.setColour(ed.accent.withAlpha(0.10f)); g.fillRoundedRectangle(r.expanded((float)i * 0.45f), h * 0.5f + (float)i * 0.45f); }
            const auto in = r.reduced(h * 0.09f); juce::ColourGradient l(ed.accent.interpolatedWith(juce::Colours::white, 0.42f), in.getCentreX(), in.getCentreY(), ed.accent.withMultipliedBrightness(0.50f), in.getX() - h * 0.1f, in.getCentreY(), true); l.addColour(0.55, ed.accent);
            g.setGradientFill(l); g.fillRoundedRectangle(in, in.getHeight() * 0.5f);
            g.setGradientFill({juce::Colours::black.withAlpha(0.0f), 0, in.getCentreY(), juce::Colours::black.withAlpha(0.30f), 0, in.getBottom(), false}); g.fillRoundedRectangle(in, in.getHeight() * 0.5f);
            g.setGradientFill({juce::Colours::white.withAlpha(0.45f), 0, in.getY(), juce::Colours::white.withAlpha(0.0f), 0, in.getY() + h * 0.32f, false}); g.fillRoundedRectangle(in.reduced(h * 0.16f, h * 0.05f).withHeight(h * 0.3f), h * 0.15f);
        }
        juce::ignoreUnused(w);
        textAt(g, fx::Fonts::of(ed.pics->fonts.bold, r.getHeight() * 0.72f), "PRO", r.getCentreX(), r.getCentreY(), r.getWidth(), on ? juce::Colour(0xff0d0d0f) : over ? ed.accent : GREY.brighter(0.15f));
    }
    void mouseEnter(const juce::MouseEvent &) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { over = false; repaint(); }
    void mouseUp(const juce::MouseEvent &e) override { if (contains(e.getPosition()) && !e.mods.isPopupMenu()) ed.setPro(!ed.proc.uiPro); }
};
/* < NAME >: the arrows step, the name opens the list */
struct FxEditor::PresetBar : juce::Component {
    FxEditor &ed; int over = 0; juce::String shown;
    explicit PresetBar(FxEditor &e) : ed(e) { setTitle("Preset"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    int zone(float x) const { const float h = (float)getHeight() * 1.2f; return x < h ? -1 : x > (float)getWidth() - h ? 1 : 2; }
    void paint(juce::Graphics &g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float h = r.getHeight(), s = h * 0.17f;
        for (int d : {-1, 1}) {
            const float x = d < 0 ? h * 0.6f : r.getWidth() - h * 0.6f, y = r.getCentreY();
            juce::Path p; p.startNewSubPath(x - (float)d * s * 0.6f, y - s); p.lineTo(x + (float)d * s * 0.6f, y); p.lineTo(x - (float)d * s * 0.6f, y + s);
            g.setColour(over == d ? ed.accent : GREY.withAlpha(0.8f));
            g.strokePath(p, juce::PathStrokeType(h * 0.075f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }
        textAt(g, fx::Fonts::of(ed.pics->fonts.semi, h * 0.72f), shown, r.getCentreX(), r.getCentreY(), r.getWidth() - h * 2.6f, over == 2 ? ed.accent : INK);
    }
    void poll() { auto n = ed.proc.getProgramName(ed.proc.getCurrentProgram()) + (ed.proc.edited() ? " *" : ""); if (n != shown) { shown = n; repaint(); } }
    void mouseMove(const juce::MouseEvent &e) override { const int z = zone(e.position.x); if (z != over) { over = z; repaint(); } }
    void mouseExit(const juce::MouseEvent &) override { over = 0; repaint(); }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!contains(e.getPosition())) return;
        const int z = zone(e.position.x);
        if (z == 2 || e.mods.isPopupMenu()) ed.presetMenu(); else ed.stepPreset(z);
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override { if (const int k = swtd::wheelSteps(this, w)) ed.stepPreset(-k); }
};
void FxEditor::Help::paint(juce::Graphics &g)
{
    const auto r = getLocalBounds().toFloat().reduced(1.5f);
    const auto c = isMouseOver() ? acc : GREY;
    if (auto *e = findParentComponentOfClass<FxEditor>()) textAt(g, fx::Fonts::of(e->pics->fonts.bold, r.getHeight() * 0.88f), "?", r.getCentreX(), r.getCentreY(), 99, c);
}
void FxEditor::Kofi::paint(juce::Graphics &g)
{
    const auto r = getLocalBounds().toFloat().reduced(1.5f);
    const auto c = isMouseOver() ? acc : GREY;
    const float d = r.getHeight();
    const auto o = r.getCentre().translated(-d * 0.035f, 0);
    juce::Path cup; cup.addRoundedRectangle(o.x - d * 0.22f, o.y - d * 0.15f, d * 0.36f, d * 0.32f, d * 0.08f, d * 0.08f, false, false, true, true);
    juce::Path ear; ear.addCentredArc(o.x + d * 0.14f, o.y - d * 0.015f, d * 0.11f, d * 0.095f, 0, 0.1f, 3.04f, true);
    g.setColour(c); g.fillPath(cup); g.strokePath(ear, juce::PathStrokeType(d * 0.055f));
}
FxEditor::Look::Look()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff121316));
    setColour(juce::PopupMenu::textColourId, INK);
    setColour(juce::PopupMenu::headerTextColourId, DIM);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(fxSpec().accent));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(0xff0d0d0f));
    setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff121316));
    setColour(juce::AlertWindow::textColourId, INK);
    setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff34373c));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff24272b));
}

/* three quiet dots instead of the bright stripes in the corner */
void FxEditor::Look::drawCornerResizer(juce::Graphics &g, int w, int h, bool over, bool)
{
    g.setColour(over ? juce::Colour(fxSpec().accent) : GREY.withAlpha(0.35f));
    const float d = (float)juce::jmin(w, h) / 9.0f;
    for (int i = 0; i < 3; i++) g.fillEllipse((float)w - d * (3 + 1.9f * (float)i), (float)h - d * (3 + 1.9f * (float)(2 - i)), d, d);
}

/* =============================================================================== the editor === */
static std::shared_ptr<FxPictures> pictures(FxProcessor &p)
{
    /* one set for all STIMMBRUCHs of a project, gone with the last of them (only the way to it is static, no picture) */
    static std::weak_ptr<FxPictures> all;
    if (!p.uiKeep) { auto s = all.lock(); if (!s) all = s = std::make_shared<FxPictures>(); p.uiKeep = s; }
    return std::static_pointer_cast<FxPictures>(p.uiKeep);
}
FxEditor::FxEditor(FxProcessor &p)
    : AudioProcessorEditor(&p), proc(p), pics(pictures(p)), grid(p.spec), accent(p.spec.accent), window(*this), tips(this, p.spec.slug, kTips)
{
    setLookAndFeel(&look);
    setOpaque(true);
    addAndMakeVisible(window);
    for (auto [prm, name] : {std::pair<int, const char *>{stimm::KEY, "KEY"}, {stimm::SCALE, "SCALE"}, {stimm::MODE, "MODE"}, {stimm::MIDI, "MIDI"}}) { picks.push_back(std::make_unique<FxPick>(*this, prm, name, false)); addAndMakeVisible(*picks.back()); }
    for (int i = 0; i < 4; i++) { picks.push_back(std::make_unique<FxPick>(*this, stimm::V1 + i, "VOICE " + juce::String(i + 1), true)); addAndMakeVisible(*picks.back()); }
    pro = std::make_unique<Pill>(*this);
    presets = std::make_unique<PresetBar>(*this);
    addAndMakeVisible(*pro);
    pro->setVisible(p.spec.pro.size() > p.spec.easy.size());
    addAndMakeVisible(*presets);
    help.acc = kofi.acc = accent;
    help.withManual(kManual, juce::String::fromUTF8(p.spec.name));
    addAndMakeVisible(help);
    addAndMakeVisible(kofi);
    tips.setFinder([](juce::Component &c, juce::Point<int> at) -> swtd::Found {
        if (auto *k = dynamic_cast<FxKnob *>(&c)) return {k->parameter(), k->label};
        if (auto *w = dynamic_cast<FxWindow *>(&c)) { if (auto *q = w->noteAt(at.toFloat())) return {q, "NOTE"}; return {nullptr, "DISPLAY"}; }
        if (auto *k = dynamic_cast<FxPick *>(&c)) return {k->parameter(), k->chip ? juce::String("VOICE") : k->caption};
        if (dynamic_cast<PresetBar *>(&c)) return {nullptr, "PRESET"};
        if (dynamic_cast<Pill *>(&c)) return {nullptr, "PRO"};
        return {};
    });
    buildKnobs();
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userArea;
    const auto sc = winmath::start(W, H, area.getWidth(), area.getHeight(), p.uiScaleSet, (double)p.uiScale.load(), winsize::last("STIMMBRUCH", -1.0));
    setResizable(true, true);
    setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * juce::jmax(0.4, sc.most)), (int)(H * juce::jmax(0.4, sc.most)));
    getConstrainer()->setFixedAspectRatio((double)W / H);
    ready = true;
    setSize((int)std::lround(W * sc.start), (int)std::lround(H * sc.start));
    swtd::fitToScreen(*this);
    refresh();
    startTimerHz(60);
}
FxEditor::~FxEditor() { stopTimer(); knobs.clear(); picks.clear(); setLookAndFeel(nullptr); }

void FxEditor::buildKnobs()
{
    knobs.clear(); built = proc.uiPro;
    for (auto &k : proc.uiPro ? grid.pro : grid.easy) {
        const auto text = k.big ? juce::String::fromUTF8(proc.spec.bigLabel) : juce::String(proc.spec.params[(size_t)k.param].name).toUpperCase();
        knobs.push_back(std::make_unique<FxKnob>(*this, k.param, text, k.r, k.labelY));
        addAndMakeVisible(*knobs.back());
    }
}
void FxEditor::setPro(bool on)
{
    proc.uiPro = on;
    buildKnobs();
    resized();
    repaint();
    refresh();
}
void FxEditor::refresh()
{
    if (built != proc.uiPro) { setPro(proc.uiPro); return; }
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    for (auto &k : knobs) k->poll(now);
    for (auto &q : picks) q->poll();
    presets->poll();
    window.tick(now, true);
}
void FxEditor::timerCallback()
{
    if (!isShowing()) return;
    if (built != proc.uiPro) setPro(proc.uiPro);     /* (the host loaded another state while the window is open) */
    if (blurred && !pulled()) { blurred = false; repaint(); }
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const unsigned b = proc.blocks;
    idle = b == seen ? idle + 1 : 0;
    seen = b;
    if (++ticks % 2 == 0) { for (auto &k : knobs) k->poll(now); for (auto &q : picks) q->poll(); presets->poll(); }
    window.tick(now, false);
}
void FxEditor::setScaleFactor(float s) { AudioProcessorEditor::setScaleFactor(s); swtd::fitToScreen(*this); }
void FxEditor::resized()
{
    if (!pro) return;
    sizedAt = juce::Time::getMillisecondCounter(); blurred = true;
    const float u = (float)getWidth() / 15.0f;
    const auto at = [u](float x, float y, float w, float h) { return juce::Rectangle<float>(w * u, h * u).withCentre({(x + 7.5f) * u, (4.1f - y) * u}); };
    const auto &w = grid.win;
    window.setBounds(at(w.x, w.y, w.w, w.h).toNearestInt());
    for (size_t i = 0; i < 4; i++) { const auto &q = grid.pills[i]; picks[i]->setBounds(at(q.first + q.second / 2, fx::Layout::PY, q.second - 0.06f, fx::Layout::PH - 0.06f).toNearestInt()); }
    {   /* the harmony's four, on the glass under the note */
        const float x = w.x + w.w / 2 - stimm::Scope::SIDE / 2, y0 = w.y + w.h / 2; for (size_t i = 0; i < 4; i++) picks[4 + i]->setBounds(at(x + (i % 2 ? 0.44f : -0.44f), y0 - 1.90f - (i / 2 ? 0.36f : 0.0f), 0.82f, 0.29f).toNearestInt());
    }
    const auto &ks = proc.uiPro ? grid.pro : grid.easy;
    for (size_t i = 0; i < knobs.size(); i++) knobs[i]->place(u, ks[i].x, ks[i].y, ks[i].labelW);
    const float y = fx::Layout::HY;
    kofi.setBounds(at(6.55f - 0.145f, y, 0.30f, 0.30f).toNearestInt());
    help.setBounds(at(6.55f - 0.625f, y, 0.30f, 0.30f).toNearestInt());
    pro->setBounds(at(6.55f - 1.375f, y, 0.66f, 0.30f).toNearestInt());
    presets->setBounds(at(pro->isVisible() ? 3.20f : 3.95f, y, 2.9f, 0.30f).toNearestInt());
    if (!ready) return;
    proc.uiScale = (float)getWidth() / (float)W;
    proc.uiScaleSet = true;
    winsize::remember("STIMMBRUCH", (double)getWidth() / W);
}
void FxEditor::makePanel(float px)
{
    const int w = juce::jmax(1, juce::roundToInt((float)getWidth() * px)), h = juce::jmax(1, juce::roundToInt((float)getHeight() * px));
    if (bg.getWidth() == w && bg.getHeight() == h && bgPro == proc.uiPro) return;
    if (pulled() && bgPro == proc.uiPro) { blurred = true; return; }
    bgPro = proc.uiPro; bgScale = px;
    bg = fx::fit(pics->of(0, bgPro), w, h); glow = fx::fit(pics->of(1, bgPro), w, h);
    juce::Graphics b(bg);
    /* the maker's tag, printed */
    const float u = (float)w / 15.0f, tw = 1.62f * u, th = tw * (float)pics->tag.getHeight() / (float)juce::jmax(1, pics->tag.getWidth());
    b.setOpacity(0.62f); b.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    b.drawImage(pics->tag, juce::Rectangle<float>((fx::Layout::M + 7.5f) * u - tw, (4.1f - fx::Layout::TY) * u - th * 0.5f, tw, th));
    back = asDrawn(bg);
}
void FxEditor::paint(juce::Graphics &g)
{
    makePanel(pixelScale(g));
    g.drawImage(back, getLocalBounds().toFloat());
}

/* ================================================================================ presets === */
void FxEditor::stepPreset(int d)
{
    const int n = proc.programCount();
    proc.setCurrentProgram((proc.getCurrentProgram() + d + n) % n);
}
void FxEditor::presetMenu()
{
    proc.loadUserPresets();
    juce::PopupMenu m;
    m.setLookAndFeel(&look);
    const int f = (int)proc.spec.presets.size(), cur = proc.getCurrentProgram();
    m.addItem(1, "INIT", true, cur == 0);
    m.addSectionHeader("SIGNATURE");
    for (int i = 1; i < f; i++) m.addItem(1 + i, proc.spec.presets[(size_t)i].name, true, cur == i);
    if (!proc.user.empty()) {
        m.addSectionHeader("YOURS");
        swtd::presets::addGrouped(m, proc.userCategories, cur - f, [this, f, cur](juce::PopupMenu &to, int i) { to.addItem(1 + f + i, proc.user[(size_t)i].name, true, cur == f + i); });
    }
    m.addSeparator();
    m.addItem(100001, "Save...");
    m.addItem(100002, "Import...");
    m.addItem(100003, "Open the folder");
    juce::Component::SafePointer<FxEditor> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presets.get()), [self](int r) {
        if (!self || r == 0) return;
        if (r < 100000) { self->proc.setCurrentProgram(r - 1); return; }
        if (r == 100001) self->askName();
        const auto dir = FxProcessor::presetFolder();
        dir.createDirectory();
        if (r == 100003) dir.startAsProcess();
        if (r == 100002) {
            self->chooser = std::make_unique<juce::FileChooser>("Import presets", juce::File::getSpecialLocation(juce::File::userHomeDirectory), "*.d4fx");
            self->chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [self](const juce::FileChooser &c) {
                if (!self) return;
                for (auto &file : c.getResults()) file.copyFileTo(FxProcessor::presetFolder().getChildFile(file.getFileName()));
                self->proc.loadUserPresets();
            });
        }
    });
}
void FxEditor::askName()
{
    dialog = std::make_unique<juce::AlertWindow>("Save preset", "Its name:", juce::MessageBoxIconType::NoIcon, this);
    dialog->setLookAndFeel(&look);
    dialog->addTextEditor("name", proc.getCurrentProgram() >= (int)proc.spec.presets.size() ? proc.getProgramName(proc.getCurrentProgram()) : juce::String());
    dialog->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<FxEditor> self(this);
    dialog->enterModalState(true, juce::ModalCallbackFunction::create([self](int r) {
        if (!self || !self->dialog) return;
        const auto name = self->dialog->getTextEditorContents("name");
        self->dialog->setVisible(false);
        if (r == 1) self->proc.writePreset(name);
        juce::MessageManager::callAsync([self] { if (self) { if (self->dialog) self->dialog->setLookAndFeel(nullptr); self->dialog = nullptr; } });
    }));
}

juce::AudioProcessorEditor *FxProcessor::createEditor() { return new FxEditor(*this); }
