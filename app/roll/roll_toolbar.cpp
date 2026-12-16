// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_toolbar.hpp"

#include <algorithm>

#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
RollToolbar::RollToolbar()
{
    static constexpr std::array<const char*, count> names{"Select", "Copy", "Paste", "Clone", "Clear", "Undo", "Redo"};
    static constexpr std::array<const char*, count> tips{
        "Select every hit of the part",
        "Copy the selection (Ctrl+C)",
        "Paste into the bar on screen (Ctrl+V)",
        "The selection again, right after itself (Ctrl+D)",
        "Remove the selection, or the whole part when nothing is selected",
        "Undo (Ctrl+Z)",
        "Redo (Ctrl+Shift+Z)"};
    for (std::size_t i = 0; i < buttons_.size(); ++i)
    {
        juce::TextButton& b = buttons_[i];
        b.setButtonText(names[i]);
        b.setTooltip(tips[i]);
        b.setWantsKeyboardFocus(false);
        b.setMouseClickGrabsKeyboardFocus(false);
        b.onClick = [this, i] {
            if (on_command)
                on_command(static_cast<Command>(i));
        };
        addAndMakeVisible(b);
    }
}

int RollToolbar::preferred_width() { return count * roll::TOOL_WIDTH + (count - 1) * spacing::SM; }

// the buttons share the width they are given, never wider than TOOL_WIDTH
void RollToolbar::resized()
{
    juce::Rectangle<int> area = getLocalBounds();
    const int width = std::min(roll::TOOL_WIDTH, (area.getWidth() - (count - 1) * spacing::SM) / count);
    for (juce::TextButton& b : buttons_)
    {
        b.setBounds(area.removeFromLeft(width).withSizeKeepingCentre(width, dimensions::BUTTON_HEIGHT));
        area.removeFromLeft(spacing::SM);
    }
}
} // namespace grms::ui
