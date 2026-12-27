/* A singer made of numbers: a glottal pulse, breath and five formants. Its true pitch is known at every moment, so what the
 * tuner says and does can be held against it. */
#pragma once
#include <cmath>
#include <functional>
#include <vector>
struct Singer {
    double sr = 48000, ph = 0, z[5][2] = {}, lp = 0; unsigned seed = 7; float air = 0.02f; const double (*form)[2] = AH;
    static constexpr double AH[5][2] = {{730, 80}, {1090, 90}, {2440, 120}, {3400, 180}, {4500, 250}}, EE[5][2] = {{270, 60}, {2290, 100}, {3010, 120}, {3600, 180}, {4600, 250}}, OH[5][2] = {{450, 70}, {800, 80}, {2830, 120}, {3500, 180}, {4500, 250}};
    static double pulse(double p) { if (p < 0.6) { const double t = p / 0.6; return (2 * t - 3 * t * t) * 2.2; } return -2.2 * std::exp(-(p - 0.6) * 28); }
    float next(double midi, float level = 1)
    {
        const double f = 440 * std::pow(2.0, (midi - 69) / 12); double g = 0; for (int i = 0; i < 4; i++) { ph += f / sr / 4; ph -= std::floor(ph); g += pulse(ph) / 4; }
        seed = seed * 1664525u + 1013904223u; const double n = (double)(seed >> 8) / 8388608.0 - 1;
        double x = g + air * n * 6 * (ph < 0.6 ? 1.0 : 0.4); const double raw = x;
        for (int i = 0; i < 5; i++) { const double r = std::exp(-3.14159265 * form[i][1] / sr), w = 6.283185307 * form[i][0] / sr, a1 = -2 * r * std::cos(w), a2 = r * r, y = x * (1 + a1 + a2) - a1 * z[i][0] - a2 * z[i][1]; z[i][1] = z[i][0]; z[i][0] = y; x = y; }
        lp += 0.28 * (raw - lp); return level * (float)(0.16 * x + 0.004 * (raw - lp));
    }
};
inline std::vector<float> sing(double sr, double sec, const std::function<double(double)> &midi, const double (*form)[2] = Singer::AH, float air = 0.02f)
{
    Singer s; s.sr = sr; s.form = form; s.air = air; std::vector<float> x((size_t)(sr * sec)); for (size_t i = 0; i < x.size(); i++) x[i] = s.next(midi((double)i / sr)); return x;
}
