// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A finger laid on a body: a muted note (the finger that struck stays), a harmonic (a finger on one antinode while the
// other hand strikes another). The finger is held still by the hand; its pulp, pressed lightly (finger::REST_FORCE),
// follows the body under it and loses PULP_ENERGY_DISSIPATED of the energy it stores at each cycle [J03]. A mode
// moving the body by A phi (phi its shape at the finger, 1 at its antinode) stores M w^2 A^2 / 2 in itself,
// k (A phi)^2 / 2 in the pulp: it loses eta = D k phi^2 / (M w^2) of its energy a cycle, and decays
// a = eta f / 2 = D k phi^2 / (4 pi M w) faster (M its modal mass, w its angular frequency). A finger on a mode's
// nodal line leaves it ringing. The shapes are the body's: the instrument gives them at the finger's place.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/finger.hpp"

namespace grms
{
class RestingFinger
{
public:
    // the decay rate (1/s) a finger on a mode's antinode adds, the mode at `angular_frequency` moving `mass_share` of
    // a body of `body_mass` (kg), the pulp hardening by `pulp_hardening` (1/m)
    static double antinode_decay(double angular_frequency, double body_mass, double mass_share, double pulp_hardening)
    {
        const double pulp_stiffness = pulp_hardening * finger::REST_FORCE;
        const double modal_mass = body_mass * mass_share;
        return finger::PULP_ENERGY_DISSIPATED.value * pulp_stiffness /
               (4.0 * std::numbers::pi * modal_mass * angular_frequency);
    }

    // what is left of each mode after one sample, each decaying `antinode_decays` faster at its antinode, with a
    // finger where the modes' shapes are `shapes` (1: undamped); what ModalBank::damp reads
    template <std::size_t Modes>
    static std::array<double, Modes> keep_per_sample(const std::array<double, Modes>& antinode_decays,
                                                     const std::array<double, Modes>& shapes, double sample_rate)
    {
        std::array<double, Modes> keep{};
        for (std::size_t m = 0; m < Modes; ++m)
            keep[m] = std::exp(-antinode_decays[m] * shapes[m] * shapes[m] / sample_rate);
        return keep;
    }
};
} // namespace grms
