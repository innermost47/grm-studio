// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan's part drawn small (a conductor's card, a list of parts): its steps along, its fields up (the ding at the
// bottom), each hit a dot as big as its circle; a muted note dimmed, a harmonic in the accent; a line at each bar.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "models/handpan/pattern.hpp"

namespace grms::ui
{
class PartMiniature
{
public:
    // `pattern` of an instrument of `fields` fields, inside `area`, looped over `steps` steps (its own when 0)
    static void paint(juce::Graphics& g, juce::Rectangle<float> area, const handpan::Pattern& pattern, int fields,
                      int steps = 0);
};
} // namespace grms::ui
