// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The interface's icons (constants/ui/icons.hpp), loaded once from the binary as outlines: each is drawn in a single
// colour, the one its role asks for, fitted to an area by its grid (not by its glyph, so icons keep their proportions
// side by side).
#pragma once

#include <array>

#include <juce_gui_basics/juce_gui_basics.h>

#include "constants/ui/icons.hpp"
#include "models/ui/icon.hpp"

namespace grms::ui
{
class IconLibrary
{
public:
    // the icons, loaded on first use (on the message thread)
    static const IconLibrary& get();

    void draw(juce::Graphics& g, Icon icon, juce::Rectangle<float> area, juce::Colour colour) const;

    // whether `icon` was found and has an outline to draw
    bool has(Icon icon) const;

private:
    IconLibrary();

    std::array<juce::Path, icons::COUNT> outlines_;
    std::array<juce::Rectangle<float>, icons::COUNT> grids_; // each icon's viewBox
};
} // namespace grms::ui
