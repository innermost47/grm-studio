// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A part of a didgeridoo, composed in front of it: its name, its bars, and what the player means to do along them,
// in the Feel lanes every instrument shares (models/feel/feel_lanes.hpp), the didgeridoo's seven
// (instruments/didgeridoo/didgeridoo_lanes.hpp).
#pragma once

#include <string>

#include "models/feel/feel_lanes.hpp"
#include "models/time_signature.hpp"

namespace grms::didgeridoo
{
struct DidgeridooPart
{
    std::string name;
    TimeSignature signature;
    int bars = 1;
    feel::FeelLanes lanes;

    bool operator==(const DidgeridooPart&) const = default;
};
} // namespace grms::didgeridoo
