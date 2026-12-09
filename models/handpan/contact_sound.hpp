// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "constants/midi.hpp"
#include "modules/exciters/finger/finger_tables.hpp"

namespace grms::handpan
{
// the finger on the steel, ready to play: for each MIDI velocity, how long the pulp pushes (samples) and the force it
// pushes with (the impacts, solved once for the whole program and never freed: a pulse may read them while a newer
// model replaces this one), and the pressure that force radiates at the listener per newton (full scale): the sheet's
// volume accelerates by F / rho_s, a baffled source, p = rho0 F / (2 pi r rho_s)
struct ContactSound
{
    std::array<int, static_cast<std::size_t>(midi::VELOCITIES)> length{}; // samples
    const FingerTables::Impacts* impacts = nullptr;
    double click_gain = 0.0; // full scale per newton
};
} // namespace grms::handpan
