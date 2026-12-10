// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A square button showing an icon (app/style/icon_library.hpp) on a raised surface: the icon in the text colour, in
// the accent when the button is on; its name is its tooltip.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "models/ui/icon.hpp"

namespace grms::ui
{
class IconButton : public juce::Button
{
public:
    IconButton(const juce::String& name, Icon icon);

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    Icon icon_;
};
} // namespace grms::ui
