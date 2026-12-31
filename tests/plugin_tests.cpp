/* STIMMBRUCH's own checks: it hears the pitch to a fraction of a cent, lands on the note and never on its neighbour, keeps a
 * vibrato that is meant to stay, sings in the key, is under a millisecond late in LIVE, and never breaks. */
#include "fxtest.h"
#include "singer.h"
#include "Plugin.h"
#include <memory>
#include "../dsp/KeyEar.h"
static double hz(double m) { return 440 * std::pow(2.0, (m - 69) / 12); }
struct Out { std::vector<float> l, r; std::vector<std::array<float, 3>> dots; int late = 0; };       /* dots: sung, tuned, note; one a millisecond */
static Out tune(voice::Settings s, std::vector<float> x, double sr, int block = 128, std::function<void(voice::Settings &, double)> at = {})
{
    auto e = std::make_unique<voice::Engine>(); e->set = s; e->prepare(sr, s.live); Out o; o.late = e->latencySamples() + (s.live && s.lead == 0 ? e->harmonyLate() : 0); const size_t n = x.size();
    x.resize(n + (size_t)o.late + (size_t)block, 0.0f); auto r = x; uint32_t seen = 0;
    for (size_t i = 0; i + (size_t)block <= x.size(); i += (size_t)block) { if (at) at(e->set, (double)i / sr); e->process(&x[i], &r[i], block); for (const uint32_t to = e->dotAt; seen < to; seen++) { auto &d = e->dots[seen % voice::Engine::numDots]; o.dots.push_back({d.sung.load(), d.tuned.load(), d.note.load()}); } }
    o.l.assign(x.begin() + o.late, x.begin() + o.late + (long)n); o.r.assign(r.begin() + o.late, r.begin() + o.late + (long)n); return o;
}
static double tone(const std::vector<float> &x, double f, double sr) { return toneDb(x, f, sr, x.size() / 2); }
void pluginTests()
{
    const double sr = 48000; const auto base = [] { voice::Settings s; s.retune = 1; s.human = 0; return s; };
    /* how well it hears: vibrato and a glide, the true pitch is known */
    for (double r : {44100.0, 48000.0, 96000.0, 192000.0}) for (int glide = 0; glide < 2; glide++) {
        const auto m = [&](double t) { return glide ? 55 + 7 * t : 57.3 + 0.5 * std::sin(6.2831853 * 5.5 * t); }; const auto o = tune(base(), sing(r, 2.0, m, Singer::AH, 0.002f), r);
        double best = 1e9; for (double late = -0.001; late < 0.004; late += 0.0002) { std::vector<double> d; for (size_t i = 200; i < 1700; i++) if (o.dots[i][0] > 0) d.push_back(100 * std::fabs(o.dots[i][0] - m((double)i * std::lround(r / 1000) / r - late))); std::sort(d.begin(), d.end()); if (d.size() > 1000) best = std::min(best, d[d.size() / 2]); }
        std::printf("  %.0f Hz, %s: heard to %.2f cents\n", r, glide ? "a glide" : "vibrato", best); CHECK(best < 0.8, "the pitch is heard %.2f cents off at %.0f Hz", best, r); }
    /* 40 cents flat: on the note, never on the one below - the old engine stuck to it now and then */
    for (int live = 0; live < 2; live++) for (double n : {41.0, 45.0, 52.0, 60.0, 69.0, 76.0, 81.0}) for (auto *f : {Singer::AH, Singer::EE, Singer::OH}) {
        auto s = base(); s.live = live; const auto o = tune(s, sing(sr, 1.6, [&](double) { return n - 0.4; }, f), sr); const double on = tone(o.l, hz(n), sr), was = tone(o.l, hz(n - 0.4), sr), low = tone(o.l, hz(n - 1), sr);
        CHECK(on > was + (n < 44 ? 15 : 20) && on > low + 20, "%s, note %.0f: not on it (%.0f, before %.0f, below %.0f dB)", live ? "LIVE" : "STUDIO", n, on, was, low); }
    /* AMOUNT 0: the voice as it was, at every rate; in LIVE the same, only later */
    for (double r : {44100.0, 48000.0, 96000.0}) for (int live = 0; live < 2; live++) { auto s = base(); s.amount = 0; s.live = live; const auto x = sing(r, 1.5, [](double t) { return 57.3 + 0.4 * std::sin(34 * t); }); const auto o = tune(s, x, r); double d = 0, p = 0; for (size_t i = 4000; i + 4000 < x.size(); i++) { d += std::pow(x[i] - o.l[i], 2); p += x[i] * x[i]; } d = 10 * std::log10(d / p + 1e-30); CHECK(d < -100, "%s at %.0f Hz, AMOUNT 0 changes the voice (%.0f dB)", live ? "LIVE" : "STUDIO", r, d); }
    { auto s = base(); s.live = true; for (double r : {44100.0, 48000.0, 96000.0}) { const auto o = tune(s, std::vector<float>(4800, 0.0f), r); std::printf("  LIVE at %.0f Hz: %.2f ms late\n", r, o.late / r * 1000); CHECK(o.late / r < 0.001, "LIVE is %.2f ms late", o.late / r * 1000); } }
    /* VIBRATO: none, as sung, twice as wide - HARD on the note all the while */
    for (int live = 0; live < 2; live++) for (float v : {0.0f, 1.0f, 2.0f}) { auto s = base(); s.vibrato = v; s.live = live; const auto o = tune(s, sing(sr, 2.5, [](double t) { return 56.7 + 0.5 * std::sin(6.2831853 * 5.6 * t); }), sr);
        /* (what really comes out: measured by a second engine that only listens) */
        const auto w = tune([] { voice::Settings q; q.amount = 0; return q; }(), o.l, sr); double lo = 99, hi = 0, mean = 0; int n = 0; for (size_t i = 700; i < 2300; i++) { const double a = w.dots[i][0]; if (a <= 0) continue; lo = std::min(lo, a); hi = std::max(hi, a); mean += a; n++; } mean /= n; const double wide = 50 * (hi - lo);
        std::printf("  %s, VIBRATO %.0f %%: +-%.0f cents round %.2f\n", live ? "LIVE" : "STUDIO", (double)v * 100, wide, mean); CHECK(std::fabs(wide - 50 * v) < 9 + 6 * v && std::fabs(mean - 57) < 0.04, "%s, VIBRATO %.1f: +-%.0f cents round %.2f", live ? "LIVE" : "STUDIO", (double)v, wide, mean); }
    /* a slide from note to note, and a wide vibrato: STUDIO changes the note once, not five times */
    { auto s = base(); const auto o = tune(s, sing(sr, 3.0, [](double t) { return (t < 1.4 ? 57.0 : t < 1.6 ? 57 + (t - 1.4) * 10 : 59.0) - 0.2 + 0.75 * std::sin(6.2831853 * 5.8 * t); }), sr); int changes = 0; float last = 0; for (auto &d : o.dots) if (d[2] > 0) { if (last > 0 && d[2] != last) changes++; last = d[2]; } std::printf("  a slide with a wide vibrato: %d changes of note\n", changes); CHECK(changes <= 2, "it flickers between the notes (%d changes)", changes); }
    /* the harmony: the right third above every step, on the chord, and on the keys; in LIVE too */
    for (int live = 0; live < 2; live++) {
        for (auto q : {std::array<double, 3>{60, 64, 63}, {62, 65, 66}, {64, 67, 68}, {71, 74, 75}}) { auto s = base(); s.live = live; s.scale = voice::MAJOR; s.lead = 0; s.harmony = 1; s.steps[0] = 2; const auto o = tune(s, sing(sr, 2.0, [&](double) { return q[0] + 0.25; }), sr); CHECK(tone(o.l, hz(q[1]), sr) > tone(o.l, hz(q[2]), sr) + 20, "the third above %.0f in C major is not %.0f", q[0], q[1]); }
        { auto s = base(); s.live = live; s.scale = voice::MAJOR; s.lead = 0; s.harmony = 1; s.steps[0] = 3; s.useChord = true; s.chord[9] = s.chord[0] = s.chord[4] = true; const auto o = tune(s, sing(sr, 2.0, [](double) { return 60.0; }), sr); CHECK(tone(o.l, hz(64), sr) > tone(o.l, hz(65), sr) + 20, "FOLLOW CHORDS: not on the chord"); }
        { auto s = base(); s.live = live; s.lead = 0; s.harmony = 1; s.keys = voice::Settings::KeysHarmony; s.held[0] = 67; const auto o = tune(s, sing(sr, 2.0, [](double) { return 59.8; }), sr); CHECK(tone(o.l, hz(67), sr) > tone(o.l, hz(60), sr) + 20, "the held key is not sung"); }
        { auto s = base(); s.live = live; s.keys = voice::Settings::KeysLead; s.held[0] = 55; const auto o = tune(s, sing(sr, 2.0, [](double) { return 57.2; }), sr); CHECK(tone(o.l, hz(55), sr) > tone(o.l, hz(57), sr) + 20, "TUNE TO KEYS: not on the key"); } }
    /* quarter tones are notes too; a note that is left out is never used */
    { auto s = base(); s.scale = 13; const auto o = tune(s, sing(sr, 2.0, [](double) { return 63.35; }), sr); CHECK(tone(o.l, hz(63.5), sr) > tone(o.l, hz(63), sr) + 15 && tone(o.l, hz(63.5), sr) > tone(o.l, hz(64), sr) + 15, "RAST has no quarter tone"); }
    { auto s = base(); s.scale = voice::MAJOR; s.mute = 1u << 4; const auto o = tune(s, sing(sr, 2.0, [](double) { return 63.8; }), sr); CHECK(tone(o.l, hz(65), sr) > tone(o.l, hz(64), sr) + 15, "a note that was left out is used"); }
    /* the key by itself */
    { std::array<float, 12> h{}; for (int n : {9, 11, 0, 2, 4, 5, 7}) h[(size_t)n] = 1; h[9] = 3; h[4] = 2; h[0] = 2; CHECK(voice::keyOf(h) == 21, "A minor is not heard as A minor"); CHECK(voice::keyOf({}) == -1, "nothing sung, but a key"); }
    /* clicks: a melody with rests, HARD, both ways of working. Above 12 kHz a click is louder than the voice */
    for (int live = 0; live < 2; live++) { auto s = base(); s.live = live; s.steps[0] = 2; s.harmony = 0.6f; const auto m = [](double t) { static const double n[] = {57, 59, 60, 64, 62, 60, 59, 55}; return n[(int)(t / 0.35) % 8] + 0.35 * std::sin(t * 9); }; Singer q; std::vector<float> x(48000 * 4); for (size_t i = 0; i < x.size(); i++) { const double t = (double)i / sr, g = std::fmod(t, 0.7); x[i] = q.next(m(t), (float)(std::min(1.0, g * 60) * std::min(1.0, std::max(0.0, (0.62 - g) * 40)))); }
        const auto o = tune(s, x, sr); const auto peak = [](const std::vector<float> &b) { fx::Biquad h[4]; for (int k = 0; k < 4; k++) h[k].hp(12000, k & 1 ? 1.31 : 0.54, 48000); float pk = 0; for (float v : b) { for (auto &f : h) v = f(v); pk = std::max(pk, std::fabs(v)); } return 20 * std::log10(pk + 1e-9f); }; const float a = peak(x), b = peak(o.l); std::printf("  %s, a melody: highest edge %.0f dB (sung: %.0f)\n", live ? "LIVE" : "STUDIO", (double)b, (double)a); CHECK(b < a + 9, "%s clicks: %.0f dB, sung %.0f", live ? "LIVE" : "STUDIO", (double)b, (double)a); }
    /* everything thrown about, MODE too, broken numbers in it: finite, not loud, silent again */
    { auto e = std::make_unique<voice::Engine>(); e->prepare(sr, false); Singer q; unsigned g = 5; const auto rnd = [&] { g = g * 1664525u + 1013904223u; return (float)(g >> 8) / 16777216.0f; }; std::vector<float> l(256), r(256); bool ok = true; float pk = 0, end = 0;
      for (int b = 0; b < 6000; b++) { for (int i = 0; i < 256; i++) { const double t = (b * 256 + i) / sr; l[(size_t)i] = b > 4500 ? 0.0f : b % 9 == 3 ? 0.3f * (rnd() - 0.5f) : q.next(40 + 40 * (0.5 + 0.5 * std::sin(t * 1.7)), 0.8f); } r = l; if (b == 900) l[7] = NAN; if (b == 901) r[9] = INFINITY;
        if (b % 11 == 0) { auto &s = e->set; s.retune = rnd(); s.amount = rnd(); s.vibrato = 2 * rnd(); s.throat = 12 * rnd() - 6; s.key = (int)(12 * rnd()); s.scale = (int)(voice::numScales * rnd()); s.mute = rnd() < 0.3f ? (unsigned)(4096 * rnd()) : 0; for (auto &v : s.steps) v = rnd() < 0.3f ? voice::OFF : (int)(19 * rnd()) - 9; s.keys = (int)(3 * rnd()); for (auto &v : s.held) v = rnd() < 0.5f ? -1 : (int)(127 * rnd()); if (b % 220 == 0) s.live = !s.live; s.useChord = rnd() < 0.3f; for (auto &c : s.chord) c = rnd() < 0.3f; }
        e->process(l.data(), r.data(), 256); for (int i = 0; i < 256; i++) { ok = ok && std::isfinite(l[(size_t)i]) && std::isfinite(r[(size_t)i]); if (b != 900 && b != 901) pk = std::max(pk, std::fabs(l[(size_t)i])); if (b > 4700) end = std::max(end, std::fabs(l[(size_t)i])); } }
      std::printf("  everything thrown about: peak %.2f, afterwards %.6f\n", (double)pk, (double)end); CHECK(ok && pk < 8 && end < 1e-4f, "thrown about: finite %d, peak %.1f, afterwards %.5f", ok, (double)pk, (double)end); }
    /* the ear for the key: chords with a kick and a snare, sixteen bars of C major, then of E flat major. Live and known ahead, any rate, any tuning, silence, broken numbers */
    for (double rate : {44100.0, 96000.0}) for (double off : {0.0, 30.0})
    {
        static const int ch[4][3] = {{0, 4, 7}, {7, 11, 14}, {9, 12, 16}, {5, 9, 12}}; const double beat = rate / 2; const int bars = 32; std::vector<float> x((size_t)(bars * 4 * beat)); unsigned g = 9;
        for (int b = 0; b < bars; b++) for (int n : ch[b % 4]) { const double f = 440 * std::pow(2.0, (48 + n + (b >= 16 ? 3 : 0) - 69 + off / 100) / 12) * 6.283185307179586 / rate; const size_t a = (size_t)(b * 4 * beat);
            for (size_t i = 0; i < (size_t)(4 * beat); i++) { const float e = (float)std::min({1.0, (double)i / 400, (4 * beat - (double)i) / 400}); float v = 0; for (int h = 1; h < 7; h++) v += (float)std::sin(f * h * (double)i) / (float)h; x[a + i] += 0.07f * e * v; } }
        for (int b = 0; b < bars * 4; b++) for (size_t i = 0; i < (size_t)(0.25 * rate); i++) { const double t = (double)i / rate; g = g * 1664525u + 1013904223u; const float w = (float)(g >> 8) / 8388608.0f - 1;
            x[(size_t)(b * beat) + i] += 0.6f * (float)(std::sin(6.283 * (48 * t + 0.2 * (1 - std::exp(-t * 35)))) * std::exp(-t * 9)) + (b % 2 ? 0.35f * w * (float)std::exp(-t * 22) : 0.0f); }
        const auto same = [](int a, int b) { return a >= 0 && voice::maskOf(a % 12, a / 12) == voice::maskOf(b, 0); };
        auto live = std::make_unique<voice::KeyEar>(); live->prepare(rate); double first = -1, second = -1; const double step = 1 / beat;
        for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i + 333 <= x.size(); i += 333) { live->process(&x[i], nullptr, 333, (double)i * step, step); const double t = (double)i / rate; if (!pass && first < 0 && same(live->key, 0)) first = t; if (!pass && t > 32 && second < 0 && same(live->key, 3)) second = t - 32; }
        int right = 0; for (int b = 0; b < bars * 4; b++) right += same(live->keyAt(b + 0.5), b < 64 ? 0 : 3);
        std::vector<voice::Notes> notes((size_t)bars * 4, voice::Notes{}); std::vector<float> w(notes.size(), 0.0f); auto ear = std::make_unique<voice::NoteEar>(); ear->prepare(rate); size_t pos = 0;
        for (; pos + 512 <= x.size(); pos += 512) ear->process(&x[pos], nullptr, 512, [&](int i, const voice::Notes &q) { const double t = (double)(pos + (size_t)i) / rate - ear->seconds(); const size_t b = (size_t)std::max(0.0, t * 2); if (b < notes.size()) { for (size_t k = 0; k < 12; k++) notes[b][k] += q[k]; w[b] += 1; } });
        for (size_t b = 0; b < notes.size(); b++) if (w[b] > 0) for (auto &v : notes[b]) v /= w[b];
        const auto keys = voice::keysOf(notes, w); int ahead = 0; for (size_t b = 0; b < keys.size(); b++) ahead += same(keys[b], b < 64 ? 0 : 3);
        std::printf("  key ear, %.0f Hz, %+.0f cents: C after %.1f s, the change after %.1f s, remembered %d of %d beats, ahead %d; tuning %+.1f\n", rate, off, first, second, right, bars * 4, ahead, (double)live->cents);
        CHECK(first >= 0 && first < 6 && second >= 0 && second < 8, "key ear: C after %.1f s, the change after %.1f s", first, second);
        CHECK(right >= bars * 4 - 6 && ahead == bars * 4, "key ear: %d and %d of %d beats", right, ahead, bars * 4); CHECK(std::fabs(live->cents - off) < 4, "key ear: tuning %.1f for %.1f", (double)live->cents, off);
    }
    { auto e = std::make_unique<voice::KeyEar>(); e->prepare(48000); std::vector<float> z(512, 0.0f); for (int i = 0; i < 400; i++) e->process(z.data(), z.data(), 512); CHECK(e->key == -1, "key ear: silence has a key"); z[3] = NAN; z[9] = INFINITY; for (int i = 0; i < 400; i++) e->process(z.data(), nullptr, 512);
      CHECK(std::isfinite(e->cents) && std::isfinite(e->sure), "key ear: broken numbers"); CHECK(voice::keysOf({}, {}).empty() && voice::keysOf(std::vector<voice::Notes>(8, voice::Notes{}), std::vector<float>(8, 0.0f))[3] == -1, "key ear: an empty song"); }
}
