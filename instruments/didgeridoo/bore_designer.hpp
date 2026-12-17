// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bore a composer chooses (models/didgeridoo/bore_design.hpp) made into an air column, and held within what was
// measured: the mouth end no narrower than the narrowest PVC pipe played [S07] [SP08] and no wider than a player's face
// seals [SP08]; the open end no narrower than the mouth (a didjeridu's bore is "irregular but flared" [W24]), no wider
// than measured [T06], nor flaring more than the 38 instruments of [S07] did; the length such that the first resonance,
// which the drone sits on, is one of the 38 instruments of [S07] (50 to 105 Hz). Lengthening the bore lowers its first
// resonance nearly as 1 / L, so that the lengths a design holds are found by a secant.
#pragma once

#include <algorithm>
#include <cmath>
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
    static BoreDesign held(const BoreDesign& design)
    {
        const BoreDesign shape = shaped(design);
        return held(shape, lengths(shape));
    }

    // its shape held (diameters, then flare), its length left: the lengths it may take follow from its shape alone
    static BoreDesign shaped(BoreDesign design)
    {
        design.mouth_diameter = within(mouth_diameters(), design.mouth_diameter);
        design.end_diameter = within(end_diameters(design.mouth_diameter), design.end_diameter);
        design.flare_start = std::clamp(design.flare_start, 0.0, 1.0);
        return design;
    }

    // a shape held, its length held within `lengths` (that shape's)
    static BoreDesign held(BoreDesign shape, const MeasuredRange& lengths)
    {
        shape.length = within(lengths, shape.length);
        return shape;
    }

    // whether two designs have the same shape, and so may take the same lengths
    static bool same_shape(const BoreDesign& a, const BoreDesign& b)
    {
        return a.mouth_diameter == b.mouth_diameter && a.end_diameter == b.end_diameter &&
               a.flare_start == b.flare_start;
    }

private:
    static constexpr double SEARCHED_UP_TO = 2.0 * FIRST_RESONANCES.high; // Hz, above every first resonance
    static constexpr double SHORTEST = 0.3, LONGEST = 5.0; // m, the search's bounds, beyond every measured one
    // m, where every search starts, whatever the design's own length: the lengths a design may take depend on its
    // diameters and flare alone, and a design held is held again unchanged
    static constexpr double SEARCH_FROM = 1.5;
    static constexpr double LENGTHENING = 1.5;              // a bore too short for the search, lengthened
    static constexpr int SECANT_STEPS = 30;
    static constexpr double CONVERGED = 1e-10;              // of the frequency

    static double cylinder_length(const BoreDesign& design) { return design.length * design.flare_start; }

    static double within(const MeasuredRange& range, double value) { return std::clamp(value, range.low, range.high); }

    // the length of this design whose first resonance is `frequency`: f1 falls nearly as 1 / L, so a secant on
    // ln f1 against ln L, from the length that law gives at SEARCH_FROM, meets it in a few steps
    static double length_at(BoreDesign design, double frequency)
    {
        const auto resonance = [&](double length) {
            design.length = length;
            return first_resonance(design);
        };
        double shorter = SEARCH_FROM, f_shorter = resonance(shorter);
        while (!std::isfinite(f_shorter) && shorter < LONGEST) // too short for a first mode below the search
            f_shorter = resonance(shorter = std::min(LONGEST, LENGTHENING * shorter));
        double length = std::clamp(shorter * f_shorter / frequency, SHORTEST, LONGEST), f = resonance(length);
        for (int i = 0; i < SECANT_STEPS && std::fabs(f / frequency - 1.0) > CONVERGED; ++i)
        {
            const double slope = std::log(f / f_shorter) / std::log(length / shorter);
            shorter = length;
            f_shorter = f;
            length = std::clamp(length * std::exp(std::log(frequency / f) / slope), SHORTEST, LONGEST);
            f = resonance(length);
        }
        return length;
    }
};
} // namespace grms::didgeridoo
