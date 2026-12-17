// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How strong a knot of a part stands in its bar: 0 the bar's first beat, 1 another beat of the signature (a note of
// 1 / denominator), 2 halfway between two beats, 3 a quarter of a beat, 4 finer. Read from whole knots, exactly.
#pragma once

#include <cstddef>

#include "constants/feel.hpp"
#include "constants/parts.hpp"
#include "models/time_signature.hpp"

namespace grms::feel
{
class MeterLevels
{
public:
    static constexpr int BAR = 0, BEAT = 1, HALF = 2, QUARTER = 3, FINER = 4;

    // knots in one beat of the signature
    static std::size_t knots_per_beat(const TimeSignature& signature)
    {
        return static_cast<std::size_t>(KNOTS_PER_BEAT * parts::QUARTER_NOTE) /
               static_cast<std::size_t>(signature.denominator);
    }

    static int of(const TimeSignature& signature, std::size_t knot)
    {
        const std::size_t beat = knots_per_beat(signature);
        const std::size_t in_beat = knot % beat;
        if (in_beat == 0)
            return (knot / beat) % static_cast<std::size_t>(signature.numerator) == 0 ? BAR : BEAT;
        if (2 * in_beat == beat)
            return HALF;
        return (4 * in_beat) % beat == 0 ? QUARTER : FINER;
    }
};
} // namespace grms::feel
