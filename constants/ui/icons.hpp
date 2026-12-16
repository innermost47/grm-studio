// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The file of each icon (models/ui/icon.hpp), in assets/icons/: Phosphor Icons, fill style (MIT, phosphor-LICENSE.txt
// beside them), drawn on a 256 grid; caret-left and caret-right are Phosphor's caret-down turned a quarter.
#pragma once

#include <array>
#include <cstddef>

#include "models/ui/icon.hpp"

namespace grms::ui::icons
{
inline constexpr std::size_t COUNT = static_cast<std::size_t>(Icon::COUNT);

inline constexpr std::array<const char*, COUNT> FILES{
    "play.svg",      "stop.svg", "record.svg", "repeat.svg",      "metronome.svg",
    "gear.svg",      "x.svg",    "folder-open.svg", "floppy-disk.svg", "caret-down.svg",
    "pause.svg",     "plus.svg", "copy.svg",   "trash.svg",       "pencil-simple.svg", "dots-three.svg",
    "caret-left.svg", "caret-right.svg",
};
} // namespace grms::ui::icons
