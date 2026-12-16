// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How large a tone field shows on the shell, against the plate its fundamental rings as
// (instruments/handpan/tone_field_network.hpp): the hammered outline one sees is not the effective plate, whose edge
// is "soft" [RS07]. The outlines measured on one hand pan [Dz] (constants/handpan/body.hpp) against the plates the
// network solves at their notes: the scale of the axes is the geometric mean of their square-rooted area ratios, its
// spread their standard deviation in log. Solved by the build (tools/solve_handpan_calibration.cpp).
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/handpan/body.hpp"
#include "instruments/handpan/tone_field_network.hpp"
#include "kit/note_names.hpp"
#include "models/measured.hpp"

namespace grms::handpan
{
class OutlineScale
{
public:
    static Measured solve()
    {
        double sum = 0.0, squares = 0.0;
        for (const MeasuredFieldAxes& field : MEASURED_FIELD_AXES)
        {
            const double fundamental = notes::frequency(notes::midi_of_spelling(field.note));
            const double plate = ToneFieldNetwork::solve(fundamental).effective_radius.value;
            const double log_scale = 0.5 * std::log(field.major * field.minor / (4.0 * plate * plate));
            sum += log_scale;
            squares += log_scale * log_scale;
        }
        const auto n = static_cast<double>(MEASURED_FIELD_AXES.size());
        const double mean = sum / n;
        return {std::exp(mean), std::sqrt(std::max(0.0, squares / n - mean * mean) * n / (n - 1.0))};
    }
};
} // namespace grms::handpan
