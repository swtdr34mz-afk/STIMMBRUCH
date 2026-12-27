/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
/* The display: what was sung is a fracture in the black glaze, what comes out is the gold it is closed with. One point per
 * millisecond, drawn between the pixels. Made for the plugin and for D4WN: it only knows the engine (dsp/Tuner.h). */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../dsp/Tuner.h"

namespace stimm
{
struct ScopeFonts { juce::Typeface::Ptr semi, bold; };

class Scope
{
public:
    /* the display's own units: 9.07 x 2.74 (the glass of the panel); the keys on the left, the note on the right */
    static constexpr float W = 9.07f, H = 2.74f, KEYS = 0.62f, SIDE = 1.86f;

    ScopeFonts fonts;
    juce::Image tile;                       /* the ground (any size) */
    int key = 0, scale = voice::CHROMATIC; unsigned mute = 0;      /* what it is tuned to */

    bool advance(const voice::Engine &, double seconds, bool awake);        /* false: nothing moves, no new picture needed */
    void render(juce::Image &software);
    void zoom(float notes, float time);     /* the wheel: >0 closer */
    int noteAt(float y01) const;            /* the key beside the lines at this height, 0..1 from the top */
    void touch() { dirty = true; }
    float span() const { return spanTo; }

private:
    struct Trace { std::vector<float> x, y, w, heat; std::vector<char> pen; void clear() { x.clear(); y.clear(); w.clear(); heat.clear(); pen.clear(); } };
    void collect(int w, int h);
    void ground(int w, int h);
    void lanes(juce::Graphics &, float u, int w, int h);
    void readout(juce::Graphics &, float u, int w, int h);
    template <class Shade> void stroke(juce::Image::BitmapData &, const Trace &, float widen, float dx, float dy, int x0, int x1, Shade &&);
    float yOf(float midi, int h) const { return (float)h * 0.5f - (midi - mid) * (float)h * 0.92f / span_; }

    const voice::Engine *eng = nullptr;
    double head = 0; uint32_t seen = 0; double lastNew = 0, run = 0;        /* where the right edge stands, in the engine's milliseconds */
    float mid = 60, midTo = 60, span_ = 13, spanTo = 13, secs = 4.2f, secsTo = 4.2f; bool found = false;
    float glow = 0, note = -1, cents = 0, vib = 0, lastNote = -1; double centsAt = 0; bool any = false, dirty = true;
    Trace sung, gold, harm[voice::numHarm], hair;
    juce::Image base; int baseW = 0, baseH = 0;
    std::vector<float> dist, nx, ny, hot, soft_; std::vector<int> touched;
};
} // namespace stimm
