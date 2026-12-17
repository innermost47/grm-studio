// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's Feel lanes (modules/feel), what its player can mean to do (models/didgeridoo/playing.hpp):
//   Breath  how hard they blow, 1 their own breath; 0 a pause, the next note attacked afresh (gated);
//   Vowel   where the tongue is, 0 low, 1 high near the palate;
//   Lips    lipped down or tightened around the drone;
//   Toot    the lips sent onto the second resonance (held: a toot starts and ends);
//   Voice   singing, how far the folds close each cycle; 0 silent (gated: each call begins and ends);
//   Pitch   the sung pitch, semitones over the drone;
//   Nose    breathing in through the nose, the cheeks blowing (held).
// And a blank part: the drone held, the breath the player's own.
#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <utility>

#include "constants/didgeridoo/lanes.hpp"
#include "constants/parts.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/feel/lane_spec.hpp"
#include "modules/feel/feel_part.hpp"

namespace grms::didgeridoo
{
class DidgeridooLanes
{
public:
    enum Lane : std::size_t
    {
        breath,
        vowel,
        lips,
        toot,
        voice,
        pitch,
        nose,
        COUNT
    };

    static std::span<const feel::LaneSpec> specs()
    {
        using feel::LaneMotion;
        static const std::array<feel::LaneSpec, COUNT> lanes{{
            {"Breath", 0.0, BREATH_MOST, 1.0, LaneMotion::gated},
            {"Vowel", 0.0, 1.0, VOWEL_NEUTRAL, LaneMotion::smooth},
            {"Lips", -1.0, 1.0, 0.0, LaneMotion::smooth},
            {"Toot", 0.0, 1.0, 0.0, LaneMotion::held},
            {"Voice", 0.0, 1.0, 0.0, LaneMotion::gated},
            {"Pitch", PITCH_LOWEST, PITCH_HIGHEST, PITCH_NEUTRAL, LaneMotion::smooth},
            {"Nose", 0.0, 1.0, 0.0, LaneMotion::held},
        }};
        return lanes;
    }

    // quarter notes in a part
    static double beats(const TimeSignature& signature, int bars)
    {
        return bars * signature.numerator * parts::QUARTER_NOTE / signature.denominator;
    }

    static DidgeridooPart blank(std::string name, const TimeSignature& signature, int bars)
    {
        return {std::move(name), signature, bars, feel::FeelPart::blank(specs(), beats(signature, bars))};
    }

    // a part whose lanes are the didgeridoo's and as long as its bars
    static bool fits(const DidgeridooPart& part)
    {
        return part.bars > 0 && feel::FeelPart::fits(part.lanes, specs()) &&
               part.lanes.knots.front().size() == feel::FeelPart::knot_count(beats(part.signature, part.bars));
    }
};
} // namespace grms::didgeridoo
