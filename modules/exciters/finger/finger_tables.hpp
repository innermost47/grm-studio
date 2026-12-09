// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The strike of every MIDI velocity, and its impact in time, solved once for the whole program: a strike depends on
// the finger only, never on the instrument or its settings. Never freed: a pulse may read an impact while a newer
// model replaces the one that pointed to it.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>

#include "constants/finger.hpp"
#include "constants/midi.hpp"
#include "models/finger_impact.hpp"
#include "models/finger_strike.hpp"
#include "modules/exciters/finger/pulp_impact.hpp"
#include "modules/exciters/finger/strike_network.hpp"

namespace grms
{
class FingerTables
{
public:
    using Strikes = std::array<FingerStrike, midi::VELOCITIES>;
    using Impacts = std::array<FingerImpact, midi::VELOCITIES>;

    // the fingertip velocity (m/s) a MIDI velocity (1-127) stands for
    static double fingertip_velocity(int midi_velocity)
    {
        return finger::TAP_VELOCITY.value * std::pow(2.0, (midi_velocity - finger::MIDI_VELOCITY_REFERENCE) /
                                                              finger::MIDI_VELOCITY_STEPS_PER_DOUBLING);
    }

    // the strikes of MIDI velocities 1-127 (index 0 is a silent strike), solved on first use
    static const Strikes& strikes()
    {
        static const Strikes table = [] {
            Strikes all{};
            for (int velocity = 1; velocity < midi::VELOCITIES; ++velocity)
                all[static_cast<std::size_t>(velocity)] = FingerStrikeNetwork::solve(fingertip_velocity(velocity));
            return all;
        }();
        return table;
    }

    // the impact of each of those strikes, followed in time on the pulp, solved on first use
    static const Impacts& impacts()
    {
        static const Impacts table = [] {
            Impacts all{};
            for (std::size_t velocity = 1; velocity < all.size(); ++velocity)
                all[velocity] = PulpImpact::simulate(strikes()[velocity]);
            return all;
        }();
        return table;
    }
};
} // namespace grms
