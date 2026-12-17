// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The player's tract wherever the tongue is, between the two positions measured (instruments/didgeridoo/
// vocal_tract_network.hpp): each branch geometrically between the low and the high tongue's (no measurement says
// what lies between: a choice), its modes (modules/resonators/vocal_tract_modes.hpp) solved once at 33 positions and
// moved linearly between the two nearest, so that a moving tongue glides the same modes.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "models/modal_response.hpp"
#include "models/vocal_tract.hpp"
#include "modules/resonators/vocal_tract_modes.hpp"

namespace grms::didgeridoo
{
class TongueModes
{
public:
    static constexpr int POSITIONS = 33;

    TongueModes(const VocalTract& low, const VocalTract& high)
    {
        for (int k = 0; k < POSITIONS; ++k)
        {
            const double t = static_cast<double>(k) / (POSITIONS - 1);
            VocalTract tract = low;
            for (std::size_t i = 0; i < tract.branches.size(); ++i)
            {
                TractBranch& b = tract.branches[i];
                const TractBranch& h = high.branches[i];
                b.resonance *= std::pow(h.resonance / b.resonance, t);
                b.quality *= std::pow(h.quality / b.quality, t);
                b.impedance *= std::pow(h.impedance / b.impedance, t);
            }
            tract.glottal_inertance *= std::pow(high.glottal_inertance / low.glottal_inertance, t);
            table_.push_back(VocalTractModes::of(tract));
        }
    }

    // the tract with the tongue at `tongue` (0 low, 1 high), written into `tract` (as many modes: nothing allocated)
    void at(double tongue, ModalResponse& tract) const
    {
        const double at = std::clamp(tongue, 0.0, 1.0) * (POSITIONS - 1);
        const auto below = std::min(static_cast<std::size_t>(at), static_cast<std::size_t>(POSITIONS - 2));
        const double w = at - static_cast<double>(below);
        const ModalResponse& a = table_[below];
        const ModalResponse& b = table_[below + 1];
        tract.poles.resize(a.poles.size());
        tract.residues.resize(a.residues.size());
        for (std::size_t n = 0; n < a.poles.size(); ++n)
        {
            tract.poles[n] = a.poles[n] + w * (b.poles[n] - a.poles[n]);
            tract.residues[n] = a.residues[n] + w * (b.residues[n] - a.residues[n]);
        }
        tract.direct = a.direct + w * (b.direct - a.direct);
        tract.proportional = a.proportional + w * (b.proportional - a.proportional);
    }

private:
    std::vector<ModalResponse> table_;
};
} // namespace grms::didgeridoo
