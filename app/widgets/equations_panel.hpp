// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The GRM's equations (assets/images/grm-equations.svg, from GRM Guitar), drawn faintly in the text colour: the side
// column of a dialog.
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class EquationsPanel : public juce::Component
{
public:
    EquationsPanel();

    void paint(juce::Graphics& g) override;

    bool loaded() const { return equations_ != nullptr; }

private:
    std::unique_ptr<juce::Drawable> equations_;
};
} // namespace grms::ui
