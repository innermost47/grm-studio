// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How much of the machine what is chosen would take (models/admission.hpp's room, scene/time_budget.hpp's load):
// told in per cent over a bar that fills, in the accent while it fits, in the refused colour once it does not.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class LoadBar : public juce::Component
{
public:
    // `load`: the share of the room's time (above 1: more than the machine plays)
    void show(double load);
    double shown() const { return load_; }

    void paint(juce::Graphics& g) override;

private:
    double load_ = 0.0;
};
} // namespace grms::ui
