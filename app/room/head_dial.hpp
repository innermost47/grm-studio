// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The head's dial: the listener seen from above, the room's x axis at its top. Its angles run clockwise from the top,
// as JUCE draws pie segments; a yaw turns the other way (models/pose.hpp: positive to the left). Drawing where the
// head faces and reading where the pointer points use this one convention.
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace grms::ui
{
class HeadDial
{
public:
    // the dial's angle (radians, clockwise from its top) where a head of `yaw` degrees faces
    static float facing(double yaw);

    // the yaw (degrees) of a head facing a pointer `offset` from the dial's centre (screen axes: y down)
    static double yaw_toward(juce::Point<float> offset);
};
} // namespace grms::ui
