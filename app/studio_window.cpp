// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_window.hpp"

#include "constants/ui/colours.hpp"
#include "constants/ui/studio_layout.hpp"

namespace grms::ui
{
StudioWindow::StudioWindow(StudioAudio& audio, const juce::String& saved_state)
    : juce::DocumentWindow("GRM Studio", juce::Colour(colours::WINDOW), juce::DocumentWindow::allButtons),
      view_(audio)
{
    setUsingNativeTitleBar(true);
    setContentNonOwned(&view_, false);
    view_.setSize(layout::WINDOW_WIDTH, layout::WINDOW_HEIGHT);
    setResizable(true, true);
    setResizeLimits(layout::WINDOW_WIDTH / 2, layout::WINDOW_HEIGHT / 2, 4 * layout::WINDOW_WIDTH,
                    4 * layout::WINDOW_HEIGHT);
    setSize(layout::WINDOW_WIDTH, layout::WINDOW_HEIGHT);
    centreWithSize(getWidth(), getHeight());
    // on the desktop before its state is restored: filling the screen is the system's (maximised), not a size
    addToDesktop();
    if (!restoreWindowStateFromString(saved_state))
        setFullScreen(true);
    setVisible(true);
    view_.grabKeyboardFocus();
}

void StudioWindow::closeButtonPressed() { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
} // namespace grms::ui
