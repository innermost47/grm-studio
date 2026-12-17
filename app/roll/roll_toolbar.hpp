// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The roll's commands in a row (GRM Hand Pan v0.2.3's RollToolbar): Select (the whole part), Copy, Paste, Clone,
// Clear, Undo, Redo, each named with its shortcut by its tooltip. They never take the keyboard from the roll, so that
// its shortcuts keep working after a click.
#pragma once

#include <array>
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class RollToolbar : public juce::Component
{
public:
    enum Command
    {
        select_all,
        copy,
        paste,
        clone,
        clear,
        undo,
        redo,
        count
    };

    RollToolbar();

    std::function<void(Command)> on_command;

    // the width the buttons need
    static int preferred_width();

    // command `command` offered (its button enabled) or not
    void offer(Command command, bool offered) { buttons_[command].setEnabled(offered); }
    bool offered(Command command) const { return buttons_[command].isEnabled(); }

    void resized() override;

private:
    std::array<juce::TextButton, count> buttons_;
};
} // namespace grms::ui
