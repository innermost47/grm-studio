// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A titled panel: a surface outlined by a hairline, its title in upper case at the top; what it holds goes in its
// content area.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class Panel : public juce::Component
{
public:
    explicit Panel(const juce::String& title);

    void paint(juce::Graphics& g) override;

    // where the panel's children go: under the title, inside the padding
    juce::Rectangle<int> content() const;

private:
    juce::String title_;
};
} // namespace grms::ui
