// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A thin bar between two areas, dragged up or down to share the height between them (Anthony, 16/12/2026: the cards'
// area made taller by a drag of the mouse). It says how far it was dragged; its owner lays the areas out.
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class SplitHandle : public juce::Component
{
public:
    SplitHandle();

    // the drag began
    std::function<void()> on_start;
    // dragged `dy` px down from where it began (negative: up)
    std::function<void(int)> on_drag;
    // the drag ended
    std::function<void()> on_end;

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    bool over_ = false;
};
} // namespace grms::ui
