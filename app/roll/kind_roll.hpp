// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The roll of a kind of instrument (app/roll/roll_panel.hpp holds it between its header, its navigator and its
// toolbar): a hand pan's, one line a step (app/roll/hand_pan_roll.hpp); a didgeridoo's, its Feel lanes stacked
// (app/roll/didgeridoo_roll.hpp). Each makes its changes to the session's parts at once, one step of the studio's
// history a gesture.
#pragma once

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/roll_toolbar.hpp"
#include "models/ghost_note.hpp"

namespace grms::ui
{
class KindRoll : public juce::Component
{
public:
    // called after each change the roll makes to the part
    std::function<void()> on_changed;
    // called when Escape is pressed with nothing selected
    std::function<void()> on_leave;

    // instrument `instrument`'s part `part` composed (another one: nothing selected)
    virtual void show(std::size_t instrument, int part) = 0;
    std::size_t instrument() const { return instrument_; }
    int part() const { return part_; }

    // what the others play in the card composed, shown with the part
    virtual void set_ghosts(std::vector<GhostNote> ghosts) { ghosts_ = std::move(ghosts); }
    const std::vector<GhostNote>& ghosts() const { return ghosts_; }

    // a frame of the display at `seconds` (VBlankAttachment; also for a roll drawn without a display): the part read
    // again if it changed, the playhead
    virtual void advance(double seconds) = 0;

    // whether this roll offers one of the toolbar's commands on the part (undo and redo are the studio's: the panel's),
    // and the command done
    virtual bool offers(RollToolbar::Command command) const = 0;
    virtual void command(RollToolbar::Command command) = 0;

protected:
    std::size_t instrument_ = 0;
    int part_ = -1;
    std::vector<GhostNote> ghosts_;
};
} // namespace grms::ui
