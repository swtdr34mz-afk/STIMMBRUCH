/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
/* STIMMBRUCH: a voice tuner that sings along. The work is done in dsp/Tuner.h (the same file as in D4WN); here are its
 * parameters, its sounds, and the way between the two. */
#include "Plugin.h"
using namespace fx;

/* the harmony's menu: steps in the scale */
static const char *const kMode[] = {"STUDIO", "LIVE"}, *const kKeys[] = {"OFF", "TUNE TO KEYS", "HARMONY"}, *const kNote[] = {"ON", "OFF"},
    *const kKey[] = {"AUTO", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"},
    *const kStep[] = {"OFF", "OCTAVE DOWN", "SIXTH DOWN", "FIFTH DOWN", "FOURTH DOWN", "THIRD DOWN", "DOUBLE", "THIRD UP", "FOURTH UP", "FIFTH UP", "SIXTH UP", "OCTAVE UP", "TENTH UP"};
static const int kSteps[] = {voice::OFF, -7, -5, -4, -3, -2, 0, 2, 3, 4, 5, 7, 9};
static const char *const *scaleNames() { static const char *n[voice::numScales]; for (int i = 0; i < voice::numScales; i++) n[i] = voice::kScales[i].name; return n; }
int stimm::stepsOf(int choice) { return kSteps[choice < 0 ? 0 : choice > NSTEP ? NSTEP : choice]; }

const Spec &fxSpec()
{
    using namespace stimm;
    static const Spec s = [] {
        Spec q{"STIMMBRUCH", "STIMMBRUCH", "stimmbruch", "VOICE TUNER", 0xffffb04au, 5, Lay::L2,
            {{"retune", "Retune", 0, 1, 0.55f, Unit::Pct, 0, nullptr, "NATURAL", "HARD"},
             {"amount", "Amount", 0, 1, 1},
             {"vibrato", "Vibrato", 0, 2, 1, Unit::Pct, 0, nullptr, "NONE"},
             {"throat", "Throat", -6, 6, 0, Unit::Semi},
             {"lead", "Lead", 0, 1, 1},
             {"harmony", "Harmony", 0, 1, 0.5f},
             {"human", "Human", 0, 1, 0.5f},
             {"width", "Width", 0, 1, 0.7f},
             {"mode", "Mode", 0, 1, 0, Unit::Choice, 0, kMode},
             {"key", "Key", 0, 12, 0, Unit::Choice, 0, kKey},
             {"scale", "Scale", 0, (float)(voice::numScales - 1), voice::MAJOR, Unit::Choice, 0, scaleNames()},
             {"voice1", "Voice 1", 0, NSTEP, 0, Unit::Choice, 0, kStep},
             {"voice2", "Voice 2", 0, NSTEP, 0, Unit::Choice, 0, kStep},
             {"voice3", "Voice 3", 0, NSTEP, 0, Unit::Choice, 0, kStep},
             {"voice4", "Voice 4", 0, NSTEP, 0, Unit::Choice, 0, kStep},
             {"midi", "MIDI", 0, 2, 0, Unit::Choice, 0, kKeys}},
            RETUNE, "RETUNE", {VIBRATO, THROAT, HARMONY, WIDTH}, {AMOUNT, VIBRATO, THROAT, LEAD, HARMONY, HUMAN, WIDTH},
            {{"INIT", {}},
             {"GOLDEN HOUR", {{RETUNE, 0.42f}, {VIBRATO, 1}, {V1, 7}, {V2, 5}, {HARMONY, 0.38f}, {HUMAN, 0.65f}, {WIDTH, 0.9f}}},
             {"NEON ANGEL", {{RETUNE, 1}, {VIBRATO, 0}, {V1, 11}, {V2, 9}, {HARMONY, 0.30f}, {HUMAN, 0.2f}, {WIDTH, 1}}},
             {"CATHEDRAL", {{RETUNE, 0.7f}, {VIBRATO, 0.8f}, {V1, 7}, {V2, 9}, {V3, 1}, {V4, 11}, {HARMONY, 0.6f}, {HUMAN, 0.8f}, {WIDTH, 1}}}}};
        static const char *id[] = {"noteC", "noteCs", "noteD", "noteDs", "noteE", "noteF", "noteFs", "noteG", "noteGs", "noteA", "noteAs", "noteB"},
                          *nm[] = {"Note C", "Note C#", "Note D", "Note D#", "Note E", "Note F", "Note F#", "Note G", "Note G#", "Note A", "Note A#", "Note B"};
        for (int i = 0; i < 12; i++) q.params.push_back({id[i], nm[i], 0, 1, 0, Unit::Choice, 0, kNote});
        return q;
    }();
    return s;
}

namespace
{
struct Tuner : stimm::Core {
    void prefer(const float *p) override { e.set.live = p[stimm::MODE] > 0.5f; }
    int most = 0;
    void prepare(double sr, int) override { e.prepare(sr, false); most = e.latencySamples(); e.prepare(sr, e.set.live); most = std::max(most, e.latencySamples()); reset(); }
    void reset() override { e.reset(); }
    int latency() const override { return e.latencySamples(); }
    int maxLatency() const override { return most; }
    double tail() const override { return 0.25; }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        using namespace stimm;
        auto &s = e.set;
        s.retune = p[RETUNE]; s.amount = p[AMOUNT]; s.vibrato = p[VIBRATO]; s.throat = p[THROAT]; s.lead = p[LEAD]; s.harmony = p[HARMONY]; s.human = p[HUMAN]; s.width = p[WIDTH];
        s.live = p[MODE] > 0.5f; s.keys = (int)(p[MIDI] + 0.5f);
        for (int i = 0; i < 4; i++) { s.steps[i] = stepsOf((int)(p[V1 + i] + 0.5f)); s.held[i] = h.held[i]; }
        s.mute = 0; for (int i = 0; i < 12; i++) if (p[NOTE + i] > 0.5f) s.mute |= 1u << i;
        /* the key: yours, or what the voice sings by itself (the scale CHROMATIC needs no key) */
        s.scale = (int)(p[SCALE] + 0.5f); s.autoKey = p[KEY] < 0.5f && s.scale != voice::CHROMATIC; s.key = p[KEY] < 0.5f ? 0 : (int)(p[KEY] - 0.5f);
        e.process(L, R, n);
        float pk = 0; for (int i = 0; i < n; i++) pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        m[0].store(std::max(pk, m[0].load(std::memory_order_relaxed) * 0.9f), std::memory_order_relaxed);
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Tuner>(); }
