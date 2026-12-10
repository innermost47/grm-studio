// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window: the studio view (app/studio_view.hpp), dressed by the studio's look and feel, closing the
// application when closed. It opens as it was left (app/preferences/studio_preferences.hpp), filling the screen at the
// first launch.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_view.hpp"

namespace grms::ui
{
class StudioWindow : public juce::DocumentWindow
{
public:
    // `saved_state`: ResizableWindow::getWindowStateAsString of the last launch, empty at the first
    StudioWindow(StudioAudio& audio, const juce::String& saved_state);

    // the view, to tell it a session opened
    StudioView& view() { return view_; }

    void closeButtonPressed() override;

private:
    StudioView view_;
};
} // namespace grms::ui
