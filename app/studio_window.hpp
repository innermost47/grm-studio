// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window: the studio view (app/studio_view.hpp), dressed by the studio's look and feel, closing the
// application when closed (which asks first when the project has changes). It opens as it was left
// (app/preferences/studio_preferences.hpp), filling the screen at the first launch; its menus along its top (in the
// system's bar on macOS), its title the project's name, marked when it has changes (read at every frame of the
// display, VBlankAttachment).
#pragma once

#include <functional>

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
    ~StudioWindow() override;

    // the view, to tell it a session opened
    StudioView& view() { return view_; }

    // `menu` shown (it must outlive the window), the title `title` gives
    void show(juce::MenuBarModel& menu, std::function<juce::String()> title);

    void closeButtonPressed() override;

private:
    StudioView view_;
    std::function<juce::String()> title_;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
