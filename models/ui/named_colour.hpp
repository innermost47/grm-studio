// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A colour of the interface and the name it is shown by (ARGB, without JUCE).
#pragma once

#include <cstdint>

namespace grms::ui
{
struct NamedColour
{
    const char* name;
    std::uint32_t colour;
};
} // namespace grms::ui
