// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What an absorption filter applies (modules/reverb/absorption_filter.hpp): a broadband gain, a one-pole low-pass
// (1 - p) / (1 - p z^-1) and a graphic equalizer. What a delay of a room's network loses per pass, or how a source's
// send is shaped (models/tail_send.hpp); fitted by modules/reverb/absorption_filter_design.hpp. Zero until a design is
// applied: silent.
#pragma once

#include <array>

#include "constants/room_tail.hpp"
#include "models/biquad_coefficients.hpp"

namespace grms
{
struct AbsorptionSettings
{
    double gain = 0.0;
    double pole = 0.0;
    std::array<BiquadCoefficients, room_tail::EQ_SECTIONS> eq{};

    bool operator==(const AbsorptionSettings&) const = default;
};
} // namespace grms
