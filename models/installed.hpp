// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where an instrument of a stand is installed (session/players/stand_installer.hpp): its pose in the room, and whether
// it rests on its player's body (a hand pan on the lap: the knees close its opening; a didgeridoo at the lips) rather
// than on a stand, and whether it leans on its support (a didgeridoo too short to reach the floor: no hand holds it).
#pragma once

#include "models/pose.hpp"

namespace grms
{
struct Installed
{
    Pose pose;
    bool on_body = false;
    bool supported = false;
};
} // namespace grms
