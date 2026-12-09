// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The type of the interface: Noto Sans for everything read, Michroma for the studio's name (both SIL Open Font
// License 1.1, assets/fonts/), on one scale of heights in logical pixels.
#pragma once

namespace grms::ui::typography
{
inline constexpr float CAPTION = 10.0f; // under a knob, beside a meter
inline constexpr float SMALL = 11.0f;   // panel titles, buttons (upper case)
inline constexpr float BODY = 13.0f;    // what is read
inline constexpr float HEADING = 16.0f; // a dialog's title
inline constexpr float DISPLAY = 22.0f; // the studio's name

// extra space between the letters of upper-case titles, as a share of their height
inline constexpr float TRACKING = 0.08f;
} // namespace grms::ui::typography
