// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How far apart a search grid's frequencies lie: at least `absolute` (Hz), or a share `relative` of the frequency it
// steps from, whichever is wider. A grid finer than the sharpest peak of quality Q at every frequency needs a step
// below f / Q: relative, it has as many points from 20 to 40 Hz as from 2 to 4 kHz.
#pragma once

#include <algorithm>

namespace grms
{
struct GridStep
{
    double absolute = 0.0; // Hz
    double relative = 0.0; // of the frequency

    double at(double frequency) const { return std::max(absolute, relative * frequency); }
};
} // namespace grms
