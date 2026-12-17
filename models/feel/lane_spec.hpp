// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What an instrument says of one of its Feel lanes: its name, the values it takes, the value a blank part writes on
// it, how it moves between knots. The Feel (modules/feel) knows nothing else of the instrument.
#pragma once

#include <string>

#include "models/feel/lane_motion.hpp"

namespace grms::feel
{
struct LaneSpec
{
    std::string name;
    double low = 0.0;     // a gated lane is silent there
    double high = 1.0;
    double neutral = 0.0; // what a blank part plays
    LaneMotion motion = LaneMotion::smooth;

    bool operator==(const LaneSpec&) const = default;
};
} // namespace grms::feel
