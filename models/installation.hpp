// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a sort of instrument installs before its player (models/instrument_kind.hpp,
// session/players/stand_installer.hpp): where it rests when they sit and when they stand, how far it reaches out from
// its axis, how far it reaches down (the floor stops it) and up to where the hands play it (what is held near the
// player's elbow, constants/work_height.hpp).
#pragma once

#include "models/body_place.hpp"

namespace grms
{
struct Installation
{
    BodyPlace seated = BodyPlace::lap;
    BodyPlace standing = BodyPlace::before_hips;
    double radius = 0.25;      // m, from its axis to its edge, level
    double half_height = 0.12; // m, from its pose to its lowest point: the least height it stands at, on the floor
    double hands_above = 0.12; // m, from its pose up to where the hands play it
};
} // namespace grms
