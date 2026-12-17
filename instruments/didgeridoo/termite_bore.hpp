// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bore eaten by termites: "irregular but flared" [W24], its profile never published, "unknown even to the
// experimenters" [S07]. The design a composer chooses (models/didgeridoo/bore_design.hpp) is its overall shape; along
// it, every GALLERY_SPACING, a diameter is drawn within GALLERY_DEPTH of the design's, the ends kept (the mouth the
// player seals, the open end), truncated cones between them; its walls are rough (TERMITE_WALL_LOSS). One tree, one
// bore: the same seed draws the same instrument. A draw is kept only if its impedance leaves none of the ranges of
// [S07]'s 38 instruments that the smooth design holds (instruments/didgeridoo/bore_signature_meter.hpp); a tree with
// no such draw among MAX_DRAWS gives the smooth design.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "constants/didgeridoo/bore.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/bore_signature_meter.hpp"
#include "kit/white_noise.hpp"
#include "models/bore_profile.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "modules/resonators/bore_impedance.hpp"

namespace grms::didgeridoo
{
class TermiteBore
{
public:
    static constexpr int MAX_DRAWS = 32;

    // the bore of this design that this tree gives
    static BoreProfile of(const BoreDesign& design, std::uint64_t tree)
    {
        const BoreProfile smooth = BoreDesigner::profile(design, TERMITE_WALL_LOSS);
        const auto kept = held(smooth);
        WhiteNoise noise(tree);
        for (int i = 0; i < MAX_DRAWS; ++i)
        {
            BoreProfile eaten = drawn(design, noise);
            if ((kept & ~held(eaten)).none())
                return eaten;
        }
        return smooth;
    }

    // one draw of the galleries along the design
    static BoreProfile drawn(const BoreDesign& design, WhiteNoise& noise)
    {
        const auto pieces = std::max(1L, std::lround(design.length / GALLERY_SPACING));
        const double step = design.length / static_cast<double>(pieces);
        std::vector<double> diameters;
        for (long i = 0; i <= pieces; ++i)
        {
            const double diameter = BoreDesigner::diameter_at(design, step * static_cast<double>(i));
            const bool end = i == 0 || i == pieces;
            // next() is uniform in [-0.5, 0.5)
            diameters.push_back(end ? diameter : diameter * (1.0 + 2.0 * GALLERY_DEPTH * noise.next()));
        }
        BoreProfile profile{{}, TERMITE_WALL_LOSS};
        for (long i = 0; i < pieces; ++i)
            profile.segments.push_back({step, diameters[static_cast<std::size_t>(i)],
                                        diameters[static_cast<std::size_t>(i + 1)]});
        return profile;
    }

private:
    static BoreSignatureMeter::Ranges held(const BoreProfile& profile)
    {
        return BoreSignatureMeter::held(BoreSignatureMeter::of(BoreImpedance(profile)));
    }
};
} // namespace grms::didgeridoo
