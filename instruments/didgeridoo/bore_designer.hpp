// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bore a composer chooses (models/didgeridoo/bore_design.hpp) made into an air column, and held within what was
// measured: the mouth end no narrower than the narrowest PVC pipe played [S07] [SP08] and no wider than a player's face
// seals [SP08]; the open end no narrower than the mouth (a didjeridu's bore is "irregular but flared" [W24]), no
// wider than measured [T06], nor flaring more than the 38 instruments of [S07] did; the length such that the first resonance, which the drone sits on, is one of the 38
// instruments of [S07] (50 to 105 Hz). Lengthening the bore lowers its first resonance, so that the lengths a design
// holds are found by bisection.
#pragma once

#include <algorithm>
#include <limits>
#include <numbers>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "models/bore_profile.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/measured_range.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"

namespace grms::didgeridoo
{
class BoreDesigner
{
public:
    // the column of a design, its walls as rough as `wall_loss` (beta of [F06] Eq. (4))
    static BoreProfile profile(const BoreDesign& design, double wall_loss = air_columns::SMOOTH_WALL_LOSS)
    {
        const double cylinder = cylinder_length(design);
        const double cone = design.length - cylinder;
        std::vector<BoreSegment> segments;
        if (cylinder > 0.0)
            segments.push_back({cylinder, design.mouth_diameter, design.mouth_diameter});
        if (cone > 0.0)
            segments.push_back({cone, design.mouth_diameter, design.end_diameter});
        return {std::move(segments), wall_loss};
    }

    // its diameter `x` metres from the mouth
    static double diameter_at(const BoreDesign& design, double x)
    {
        const double cylinder = cylinder_length(design);
        return x <= cylinder ? design.mouth_diameter
                             : design.mouth_diameter + (design.end_diameter - design.mouth_diameter) * (x - cylinder) /
                                                           (design.length - cylinder);
    }

    // its first free mode (Hz), the one the lips are tuned from; infinite when it lies above twice the highest measured
    static double first_resonance(const BoreDesign& design)
    {
        const BoreImpedance bore(profile(design));
        const auto modes = BoreModes::free_modes(bore, SEARCHED_UP_TO);
        return modes.empty() ? std::numeric_limits<double>::infinity()
                             : modes.front().imag() / (2.0 * std::numbers::pi);
    }

    // the mouth diameters a player seals
    static constexpr MeasuredRange mouth_diameters() { return {PVC_DIAMETERS.low, WIDEST_SEALED_MOUTH}; }

    // the open end's diameters, for a mouth this wide
    static constexpr MeasuredRange end_diameters(double mouth_diameter)
    {
        return {mouth_diameter, std::min(FAR_END_DIAMETERS.high, FLARE_RATIOS.high * mouth_diameter)};
    }

    // the lengths of this design whose first resonance was measured
    static MeasuredRange lengths(const BoreDesign& design)
    {
        return {length_at(design, FIRST_RESONANCES.high), length_at(design, FIRST_RESONANCES.low)};
    }

    // the design held within what was measured: diameters first, then the flare, then the length
    static BoreDesign held(BoreDesign design)
    {
        design.mouth_diameter = within(mouth_diameters(), design.mouth_diameter);
        design.end_diameter = within(end_diameters(design.mouth_diameter), design.end_diameter);
        design.flare_start = std::clamp(design.flare_start, 0.0, 1.0);
        design.length = within(lengths(design), design.length);
        return design;
    }

private:
    static constexpr double SEARCHED_UP_TO = 2.0 * FIRST_RESONANCES.high; // Hz, above every first resonance
    static constexpr double SHORTEST = 0.3, LONGEST = 5.0; // m, the bisection's bounds, beyond every measured one
    static constexpr int BISECTIONS = 40;                   // 5 m / 2^40: far below a millimetre

    static double cylinder_length(const BoreDesign& design) { return design.length * design.flare_start; }

    static double within(const MeasuredRange& range, double value) { return std::clamp(value, range.low, range.high); }

    // the length of this design whose first resonance is `frequency`
    static double length_at(BoreDesign design, double frequency)
    {
        double shorter = SHORTEST, longer = LONGEST;
        for (int i = 0; i < BISECTIONS; ++i)
        {
            design.length = 0.5 * (shorter + longer);
            (first_resonance(design) > frequency ? shorter : longer) = design.length;
        }
        return 0.5 * (shorter + longer);
    }
};
} // namespace grms::didgeridoo
