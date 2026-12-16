// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's shadow on the floor (Anthony, 16/12/2026: to see where it stands), under a light straight above
// (constants/ui/room_view.hpp): as wide as the instrument, darkest under its axis, blurred the more the higher it
// stands, as a penumbra widens with the distance to what it falls on.
#pragma once

#include <juce_graphics/juce_graphics.h>

#include "app/room/room_camera.hpp"
#include "models/vector3.hpp"

namespace grms::ui
{
class FloorShadow
{
public:
    // the shadow of what stands at `at` (its axis, `at.z` above the floor), `radius` (m) from its axis to its edge
    static void paint(juce::Graphics& g, const RoomCamera& camera, const Vector3& at, double radius);
};
} // namespace grms::ui
