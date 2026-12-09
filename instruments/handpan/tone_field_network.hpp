// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The network of one tone field, tuned to a note: its modes (the tuned ones 1:2:3 within the measured spread, the
// untuned ones at their measured ratios), how long each rings (the loss law), and the radius of the steel plate that
// rings at that fundamental. The loss law is measured on the tuned modes only; it does not depend on a mode's
// frequency (its slope is on the field's fundamental), so the untuned modes take the mean of the tuned modes' T60,
// with the spread between them as its uncertainty.
#pragma once

#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "constants/handpan/body.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/handpan/tone_fields.hpp"
#include "constants/materials.hpp"
#include "grm.hpp"
#include "instruments/handpan/loss_law_network.hpp"
#include "kit/network.hpp"
#include "models/handpan/tone_field.hpp"

namespace grms::handpan
{
class ToneFieldNetwork
{
public:
    // the tone field tuned to `fundamental` (Hz)
    static ToneField solve(double fundamental, const LossLaw& law = LossLawNetwork::shared())
    {
        using materials::STEEL_DENSITY;
        using materials::STEEL_POISSON_RATIO;
        using materials::STEEL_YOUNG_MODULUS;
        const auto mode_name = LossLawNetwork::mode_name;
        grm::Network net;
        for (int m = 0; m < FIELD_MODES; ++m)
            net.add_node(mode_name("f", m + 1), fundamental * FIELD_MODE_SHAPES[static_cast<std::size_t>(m)].ratio);
        for (auto [name, start] : {std::pair{"E", STEEL_YOUNG_MODULUS.value}, {"rho", STEEL_DENSITY.value},
                                   {"nu", STEEL_POISSON_RATIO.value}, {"nu_term", 0.9}, {"h", SHELL_THICKNESS.value},
                                   {"lambda2", 7.0}, {"a", 0.1}})
            net.add_node(name, start);
        net.add_node("slope", law.slope, true);

        // the tuning: a tuner's aim, which real fields reach within the measured spread; the untuned modes sit where
        // the dome puts them [MR07]
        for (int m = 1; m < FIELD_MODES; ++m)
        {
            const FieldModeShape& shape = FIELD_MODE_SHAPES[static_cast<std::size_t>(m)];
            net.add_log(std::string("ratio of ") + shape.name, {{mode_name("f", m + 1), 1}, {"f1", -1}},
                        std::log10(shape.ratio), shape.spread / std::numbers::ln10);
        }

        // the plate: f1 a^2 sqrt(12 rho (1 - nu^2)) / (lambda2 h sqrt(E)) = 1 / (2 pi)
        net.add_sum("Poisson factor", {{"nu_term", 1}, {"nu", 1}}, 1.0, 1e-9, {{"nu", 2.0}});
        net.add_log("plate fundamental",
                    {{"f1", 1}, {"a", 2}, {"rho", 0.5}, {"nu_term", 0.5}, {"E", -0.5}, {"h", -1}, {"lambda2", -1}},
                    -std::log10(2.0 * std::numbers::pi * std::sqrt(12.0)), 1e-9);

        // the losses
        std::map<std::string, grm::Measurement> measured{
            {"f1", {fundamental, 1e-9}},
            {"E", network::measurement(STEEL_YOUNG_MODULUS)},
            {"rho", network::measurement(STEEL_DENSITY)},
            {"nu", network::measurement(STEEL_POISSON_RATIO)},
            {"h", network::measurement(SHELL_THICKNESS)},
            {"lambda2", network::between(PLATE_LAMBDA2_SIMPLY_SUPPORTED, PLATE_LAMBDA2_CLAMPED)},
            {"slope", {law.slope, law.slope_sigma}},
        };
        double mean_log = 0.0;
        for (int mode = 1; mode <= TUNED_MODES; ++mode)
        {
            const Measured& at_reference = law.t60_at_reference[static_cast<std::size_t>(mode) - 1];
            const std::string t60_ref = mode_name("t60_ref_", mode);
            net.add_node(t60_ref, at_reference.value);
            measured[t60_ref] = network::measurement(at_reference);
            mean_log += std::log10(at_reference.value) / TUNED_MODES;
        }
        // the untuned modes: the mean of the tuned modes' T60 at the reference, uncertain by the spread between them
        double spread = 0.0;
        for (const Measured& at_reference : law.t60_at_reference)
            spread += std::pow(std::log10(at_reference.value) - mean_log, 2) / (TUNED_MODES - 1);
        net.add_node("t60_ref_untuned", std::pow(10.0, mean_log));
        std::vector<std::pair<std::string, double>> mean_terms{{"t60_ref_untuned", 1.0}};
        for (int mode = 1; mode <= TUNED_MODES; ++mode)
            mean_terms.push_back({mode_name("t60_ref_", mode), -1.0 / TUNED_MODES});
        net.add_log("untuned modes ring as the mean of the tuned", mean_terms, 0.0, std::sqrt(spread));

        for (int m = 0; m < FIELD_MODES; ++m)
        {
            const std::string t60 = mode_name("t60_", m + 1);
            const std::string t60_ref = m < TUNED_MODES ? mode_name("t60_ref_", m + 1) : "t60_ref_untuned";
            net.add_node(t60, law.t60_at_reference[0].value);
            LossLawNetwork::add_decay_relation(net, "decay of mode " + std::to_string(m + 1), t60, t60_ref, "slope",
                                               "f1");
        }
        const auto r = net.solve(measured);
        if (!r.converged)
            throw std::runtime_error("the tone field network did not converge at " + std::to_string(fundamental) +
                                     " Hz");

        ToneField field{fundamental, network::measured(r, net, "a"), {}};
        for (int m = 0; m < FIELD_MODES; ++m)
            field.modes.push_back({network::measured(r, net, mode_name("f", m + 1)),
                                   network::measured(r, net, mode_name("t60_", m + 1)),
                                   FIELD_MODE_SHAPES[static_cast<std::size_t>(m)].multipole_order});
        return field;
    }
};
} // namespace grms::handpan
