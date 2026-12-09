// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The losses of a handpan's tuned modes, from the 84 T60 of [A15] (constants/handpan/decay_measurements.hpp): one T60
// at the reference per mode, and how the T60 of a field changes with its fundamental. Solved once: its inputs are
// measurements.
#pragma once

#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <string>

#include "constants/handpan/decay_measurements.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/handpan/tone_fields.hpp"
#include "grm.hpp"
#include "kit/network.hpp"
#include "models/handpan/loss_law.hpp"

namespace grms::handpan
{
class LossLawNetwork
{
public:
    // the law solved once for the whole program (its inputs never change)
    static const LossLaw& shared()
    {
        static const LossLaw law = solve();
        return law;
    }

    static LossLaw solve()
    {
        grm::Network net;
        for (int mode = 1; mode <= TUNED_MODES; ++mode)
            net.add_node(mode_name("t60_ref_", mode), DECAY_ALL.mean);
        net.add_node("slope", 0.0, true);

        const double field_spread_dex = DECAY_ALL.standard_deviation / DECAY_ALL.mean / std::numbers::ln10;
        std::map<std::string, grm::Measurement> measured;
        for (std::size_t i = 0; i < DECAY_MEASUREMENTS.size(); ++i)
        {
            const auto& m = DECAY_MEASUREMENTS[i];
            const std::string t60 = "t60_" + std::to_string(i), fundamental = "f1_" + std::to_string(i);
            net.add_node(t60, m.t60);
            net.add_node(fundamental, m.frequency / m.mode);
            add_decay_relation(net, "decay of measured field " + std::to_string(i), t60,
                               mode_name("t60_ref_", m.mode), "slope", fundamental);
            measured[t60] = {m.t60, field_spread_dex};
            measured[fundamental] = {m.frequency / m.mode, 1e-9}; // the field's fundamental, from its mode
        }
        const auto r = net.solve(measured);

        LossLaw law{};
        for (int mode = 1; mode <= TUNED_MODES; ++mode)
            law.t60_at_reference[static_cast<std::size_t>(mode) - 1] =
                network::measured(r, net, mode_name("t60_ref_", mode));
        law.slope = r["slope"];
        law.slope_sigma = r.uncertainty[static_cast<std::size_t>(net.index("slope"))];
        law.reference_frequency = LOSS_REFERENCE_FREQUENCY;
        return law;
    }

    // the node of a mode: "t60_ref_" and 2 -> "t60_ref_2"
    static std::string mode_name(const char* prefix, int mode) { return prefix + std::to_string(mode); }

    // log10(T60) = log10(T60 at the reference) + slope * log10(f1 / reference), f1 the field's fundamental: the
    // relation the loss law and the tone field share
    static void add_decay_relation(grm::Network& net, const std::string& name, const std::string& t60,
                                   const std::string& t60_at_reference, const std::string& slope,
                                   const std::string& fundamental)
    {
        const int it = net.index(t60), ir = net.index(t60_at_reference), is = net.index(slope),
                  iff = net.index(fundamental);
        net.add_fn(
            name, {t60, t60_at_reference, slope, fundamental},
            [=](const grm::Values& v) {
                return std::log10(v[it]) - std::log10(v[ir]) - v[is] * std::log10(v[iff] / LOSS_REFERENCE_FREQUENCY);
            },
            1e-9);
    }
};
} // namespace grms::handpan
