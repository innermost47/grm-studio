// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Spacing, borders and corners of the interface, in logical pixels on a grid of 4. They are never multiplied by a
// zoom: the window scales the whole interface at once (one transform), so these stay the same at every size.
#pragma once

namespace grms::ui::spacing
{
inline constexpr int XS = 2;
inline constexpr int SM = 4;
inline constexpr int MD = 8;
inline constexpr int LG = 12;
inline constexpr int XL = 16;
inline constexpr int XXL = 24;
} // namespace grms::ui::spacing

namespace grms::ui::borders
{
inline constexpr float HAIRLINE = 1.0f; // panel and field outlines
inline constexpr float RING = 1.5f;     // knob tracks and pointers
inline constexpr float CORNER = 4.0f;   // every rounded rectangle
} // namespace grms::ui::borders
