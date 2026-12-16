// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"

namespace grms
{
// what is composed: the conductor's sections and every instrument's parts (by the session's order), changed together
// (a variant copies the parts it plays) and undone together
struct Composition
{
    Conductor conductor;
    std::vector<std::vector<handpan::HandPanPart>> parts;

    bool operator==(const Composition&) const = default;
};
} // namespace grms
