// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the hand pan engine renders (instruments/handpan/handpan_engine.hpp): the pressure as one hears it, the two
// channels of the stereo layout, or each point the instrument radiates from (each field, then the Gu), for the scene
// to place in the room.
#pragma once

namespace grms::handpan
{
enum class EngineOutput
{
    mono,
    stereo,
    points,
};
} // namespace grms::handpan
