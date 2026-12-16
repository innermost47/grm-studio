// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Mouse events made by hand for the interface's tests, as the display would send them to a component.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::test
{
// a mouse event on `c` at `at`, pressed at `down`, with `mods`, dragged or not, after `clicks` clicks
inline juce::MouseEvent mouse(juce::Component& c, juce::Point<float> at, juce::Point<float> down,
                              juce::ModifierKeys mods, bool dragged, int clicks = 1)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), at, mods,
                            juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
                            juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                            juce::MouseInputSource::defaultTiltY, &c, &c, now, down, now, clicks, dragged);
}

inline const juce::ModifierKeys LEFT{juce::ModifierKeys::leftButtonModifier};
inline const juce::ModifierKeys COMMAND{juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::commandModifier};
} // namespace grms::test
