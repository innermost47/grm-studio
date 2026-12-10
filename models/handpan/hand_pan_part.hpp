// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <string>

#include "models/handpan/pattern.hpp"

namespace grms::handpan
{
// a part of a hand pan, composed in front of it ("verse groove", "fill"): its name and its pattern
struct HandPanPart
{
    std::string name;
    Pattern pattern;

    bool operator==(const HandPanPart&) const = default;
};
} // namespace grms::handpan
