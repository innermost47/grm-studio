// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/settings.hpp"

namespace grms::handpan
{
// what a hand pan of the project is (models/instrument_body.hpp): what its player chose, and the parts composed for it
// (the conductor's sections say which plays when, models/conductor.hpp)
struct HandPanBody
{
    Settings settings;
    std::vector<HandPanPart> parts;

    bool operator==(const HandPanBody&) const = default;
};
} // namespace grms::handpan
