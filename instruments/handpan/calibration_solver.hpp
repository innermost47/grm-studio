// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the measurements calibrate, solved: the participation of the modes from the recordings [MUMT22], the coupling g
// and the instrument's mistuning from [A15]. Their inputs are all compiled in (recordings' levels, sourced constants,
// the networks' code), so they are solved once, when the studio is built (tools/solve_handpan_calibration.cpp), and
// never when it starts; instruments/handpan/handpan_instrument.hpp gives what that build solved.
#pragma once

#include "instruments/handpan/participation_network.hpp"
#include "instruments/handpan/sympathy_network.hpp"
#include "models/handpan/calibration.hpp"

namespace grms::handpan
{
inline Calibration solve_calibration()
{
    return {ParticipationNetwork::shared(), SympathyNetwork::shared().value, SympathyNetwork::instrument_mistuning()};
}
} // namespace grms::handpan
