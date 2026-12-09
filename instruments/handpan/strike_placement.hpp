// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the place of a strike changes. The participation of the modes is calibrated at the apex 'D' (recordings
// [MUMT22], instruments/handpan/participation_network.hpp), where the octave and the compound fifth sit on their nodal
// lines and are still excited (the dome, the elliptic outline). Away from it, a strike also pushes each of them as much
// as its shape moves there (reciprocity: a force at a point excites a mode in proportion to the mode's displacement at
// that point). The two parts are added in energy (their phase is not known), sized so that a strike at 'O' plays the
// octave 5 dB louder, at 'P' the fifth 7 dB louder [A15]. The fundamental and the untuned modes keep their
// participation: [A15] gives their levels only against the fundamental's, whatever the place.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/handpan/touch.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "models/handpan/field_point.hpp"

namespace grms::handpan
{
class StrikePlacement
{
public:
    // how much louder mode `mode` sounds when struck at `point` than at 'D' (an amplitude ratio, 1 at 'D')
    static double mode_gain(std::size_t mode, FieldPoint point)
    {
        const double boost = antinode_boost(mode);
        if (boost == 0.0)
            return 1.0;
        const double pushed = boost * FieldShapes::of_mode(mode, point);
        return std::sqrt(1.0 + pushed * pushed);
    }

private:
    // the part an antinode adds, against the part 'D' gives: sqrt(10^(gain / 10) - 1)
    static double antinode_boost(std::size_t mode)
    {
        const double gain_db = mode == 1 ? OCTAVE_GAIN_AT_O_DB : mode == 2 ? FIFTH_GAIN_AT_P_DB : 0.0;
        return gain_db > 0.0 ? std::sqrt(std::pow(10.0, gain_db / 10.0) - 1.0) : 0.0;
    }
};
} // namespace grms::handpan
