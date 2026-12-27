/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
/* Where everything stands; the panel is modelled with the same numbers (tools/design/grid.py). Units: 15 x 8.2, the origin
 * in the middle, y up. */
#pragma once
#include "Plugin.h"

namespace fx
{
struct Layout {
    static constexpr float W = 15, H = 8.2f, M = 6.55f, HY = 3.30f, TY = -3.45f, KY = -2.10f, LY = -3.03f, PY = -0.80f, PH = 0.40f, BR = 1.12f;
    static float ring(float r) { return r * 1.27f + (r < 0.8f ? 0.10f : 0.17f); }
    struct Rect { float x, y, w, h; };                  /* centre and size */
    struct Knob { int param; float x, y, r, labelY, labelW; bool big; };
    const Rect win{(-6.55f + 2.62f) / 2, (-0.22f + 2.62f) / 2, 9.17f - 0.10f, 2.84f - 0.10f};
    /* KEY, SCALE, STUDIO | LIVE, MIDI: left edge and width */
    const std::array<std::pair<float, float>, 4> pills{{{-6.55f, 1.45f}, {-4.843f, 2.75f}, {-1.836f, 2.60f}, {1.021f, 1.599f}}};
    std::vector<Knob> easy, pro;
    explicit Layout(const Spec &s)
    {
        const float bx = M - ring(BR), by = 1.07f;
        for (int full = 0; full < 2; full++) {
            auto &out = full ? pro : easy; const auto &ks = full ? s.pro : s.easy; const int n = (int)ks.size();
            out.push_back({s.big, bx, by, BR, PY - by, 2.6f, true});
            const float r = full ? 0.46f : 0.54f, e = M - ring(r), x1 = full ? e : bx;
            for (int i = 0; i < n; i++) out.push_back({ks[(size_t)i], -e + (x1 + e) * (float)i / (float)(n - 1), KY, r, LY - KY, std::min(2.4f, (x1 + e) / (float)(n - 1) - 0.14f), false});
        }
    }
};
} // namespace fx
