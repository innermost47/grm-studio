// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "constants/handpan/sound.hpp"
#include "models/handpan/cavity_sound.hpp"
#include "models/handpan/contact_sound.hpp"
#include "models/handpan/field_sound.hpp"
#include "models/mode_couplings.hpp"

namespace grms::handpan
{
// everything the audio thread needs, solved off it
struct SoundModel
{
    double sample_rate = 0.0;
    int field_count = 0;
    std::array<FieldSound, static_cast<std::size_t>(MAX_FIELDS)> fields{};
    CavitySound cavity;
    ContactSound contact;
    ModeCouplings<static_cast<std::size_t>(MAX_COUPLINGS)> couplings;
    double pressure_gain = 0.0; // full scale per volume acceleration (m3/s2): rho / (4 pi r) / FULL_SCALE_PRESSURE

    // the field tuned to a MIDI note, or -1
    int field_of(int note) const
    {
        for (int i = 0; i < field_count; ++i)
            if (fields[static_cast<std::size_t>(i)].note == note)
                return i;
        return -1;
    }
};
} // namespace grms::handpan
