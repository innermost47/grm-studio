// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>

#include "models/measured.hpp"

namespace grms::handpan
{
// how strongly a strike at the sweet spot excites each kind of mode, against the fundamental, and how loud the
// finger's click above the modes is against what the plate theory gives (amplitude ratios; the click is not
// calibrated: 1, or 0 to hear the modes alone)
struct Participation
{
    Measured octave{1.0, 0.0};
    Measured fifth{1.0, 0.0};
    Measured untuned{1.0, 0.0};
    Measured click{1.0, 0.0};

    // the weight of a field's mode, by its index (0 the fundamental)
    double of_mode(std::size_t index) const
    {
        return index == 0 ? 1.0 : index == 1 ? octave.value : index == 2 ? fifth.value : untuned.value;
    }
};
} // namespace grms::handpan
