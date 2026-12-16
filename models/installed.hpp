// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where an instrument of a stand is installed (session/players/stand_installer.hpp): its pose in the room, and whether
// it rests on its player's body (a hand pan on the lap: the knees close its opening) rather than on a stand.
#pragma once

#include "models/pose.hpp"

namespace grms
{
struct Installed
{
    Pose pose;
    bool on_body = false;
};
} // namespace grms
