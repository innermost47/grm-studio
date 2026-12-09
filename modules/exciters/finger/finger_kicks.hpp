// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The velocity a finger strike gives a mode: u = w J S(f) / M, the impact's spectrum at the mode's frequency times
// the strike's impulse, over the mass the strike moves, times the mode's weight w (how strongly the strike excites it,
// against the fundamental). For every MIDI velocity, what a modal bank's kick reads. The costliest part of a model
// (49 spectra of the pulse a mode and a velocity): each mode's table is independent of the others.
#pragma once

#include <array>
#include <cstddef>

#include "constants/midi.hpp"
#include "modules/exciters/finger/finger_tables.hpp"
#include "modules/exciters/finger/pulp_impact.hpp"

namespace grms
{
class FingerKicks
{
public:
    using Table = std::array<double, midi::VELOCITIES>;

    // m/s per MIDI velocity (index 0 is a silent strike): a mode of weight `weight` at `frequency` (Hz), the strike
    // moving `mass` (kg)
    static Table of_mode(double weight, double frequency, double mass)
    {
        const auto& strikes = FingerTables::strikes();
        const auto& impacts = FingerTables::impacts();
        Table kicks{};
        for (std::size_t velocity = 1; velocity < kicks.size(); ++velocity)
        {
            const FingerStrike& strike = strikes[velocity];
            kicks[velocity] = weight * strike.impulse.value *
                              PulpImpact::expected_spectrum(impacts[velocity], frequency, strike.contact_time.spread) /
                              mass;
        }
        return kicks;
    }
};
} // namespace grms
