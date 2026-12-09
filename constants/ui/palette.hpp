// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's raw colours, "tempered steel" (chosen by Anthony, 10/12/2026): graphite greys for the surfaces, a warm
// steel white for the text, and the temper colours steel takes when heated, a film of oxide whose thickness colours it
// by interference, from straw through bronze and purple to blue. Design choices, not measurements: no widget reads
// these directly, they go through the roles (constants/ui/colours.hpp). ARGB, without JUCE.
#pragma once

#include <cstdint>

namespace grms::ui::palette
{
// surfaces, from the deepest to the lines drawn on them
inline constexpr std::uint32_t GRAPHITE_DEEP = 0xff0e0f11;
inline constexpr std::uint32_t GRAPHITE = 0xff16171a;
inline constexpr std::uint32_t GRAPHITE_RAISED = 0xff202227;
inline constexpr std::uint32_t GRAPHITE_LINE = 0xff34373d;

// text
inline constexpr std::uint32_t STEEL_WHITE = 0xffe7e3db;
inline constexpr std::uint32_t STEEL_GREY = 0xff9b978f;

// the temper colours, in the order heat brings them
inline constexpr std::uint32_t STRAW_LIGHT = 0xffe9cf86;
inline constexpr std::uint32_t STRAW = 0xffd4a24c;
inline constexpr std::uint32_t BRONZE = 0xffa8683a;
inline constexpr std::uint32_t PURPLE = 0xff8a5a9e;
inline constexpr std::uint32_t BLUE = 0xff4c6ab4; // the lightest that keeps 3:1 on raised surfaces
inline constexpr std::uint32_t BLUE_PALE = 0xff7fa9cc;
} // namespace grms::ui::palette
