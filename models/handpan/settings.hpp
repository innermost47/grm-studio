// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "constants/air.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/handpan/sympathy.hpp"

namespace grms::handpan
{
// what the player chooses
struct Settings
{
    std::vector<int> notes;                   // MIDI notes of the tone fields, the ding first
    bool on_lap = false;                      // the knees lengthen the Gu's neck (air mode 74 Hz instead of 85 Hz)
    double temperature = air::ROOM_TEMPERATURE; // K
    unsigned instrument_seed = INSTRUMENT_SEED_DEFAULT; // which instrument: the small mistuning of its modes
    double stereo_width = STEREO_WIDTH_DEFAULT;          // 0 mono, 1 the side fields hard in one channel
    double mistuning_amount = 1.0; // of the calibrated mistuning (1: as measured, 0: every overtone on its ratio)

    bool operator==(const Settings&) const = default;
};
} // namespace grms::handpan
