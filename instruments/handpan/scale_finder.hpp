// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The makers' scale a hand pan's notes are (constants/handpan/scales.hpp), if any.
#pragma once

#include <string>
#include <vector>

#include "constants/handpan/scales.hpp"

namespace grms::handpan
{
class ScaleFinder
{
public:
    // its name, or empty for notes no maker's scale has
    static std::string name(const std::vector<int>& notes)
    {
        for (const Scale& scale : SCALES)
            if (scale.notes() == notes)
                return scale.name;
        return {};
    }
};
} // namespace grms::handpan
