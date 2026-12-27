/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
#pragma once
#include "FxCore.h"
#include "../dsp/Tuner.h"

namespace stimm
{
enum { RETUNE, AMOUNT, VIBRATO, THROAT, LEAD, HARMONY, HUMAN, WIDTH, MODE, KEY, SCALE, V1, V2, V3, V4, MIDI, NOTE };
constexpr int NSTEP = 12;
int stepsOf(int choice);                /* the harmony's menu in steps of the scale */
struct Core : fx::Engine {
    voice::Engine e;
};
} // namespace stimm
