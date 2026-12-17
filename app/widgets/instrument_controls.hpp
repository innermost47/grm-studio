// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the panel of the instrument picked lets the composer choose (app/widgets/instrument_panel.hpp), one widget per
// kind: a hand pan's scale and notes (app/widgets/hand_pan_controls.hpp), a didgeridoo's bore
// (app/widgets/didgeridoo_controls.hpp). Each row its name on the left, its value chosen in place on the right
// (app/widgets/choice_stepper.hpp).
#pragma once

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/choice_stepper.hpp"

namespace grms::ui
{
class InstrumentControls : public juce::Component
{
public:
    explicit InstrumentControls(StudioAudio& audio) : audio_(audio) {}

    // the instrument changed here: every part of the studio reads the session again
    std::function<void()> on_changed;

    // instrument `instrument` shown, read again from the session
    virtual void show(std::size_t instrument) = 0;
    // what it is, under its name ("steel · 9 fields")
    virtual juce::String summary() const = 0;
    // the height its rows take
    virtual int preferred_height() const = 0;
    // a frame of the display (what is solved in the background taken)
    virtual void advance(double) {}

    std::size_t instrument() const { return instrument_; }

protected:
    // the next row of `area` (taken from its top): where its value's stepper goes, its text on the right edge the
    // other values keep, its arrows in the margin beyond
    static juce::Rectangle<int> value_row(juce::Rectangle<int>& area);
    // where the rows lie: the panel's width less its margins
    juce::Rectangle<int> rows() const;
    // each row's name, on its left
    void paint_names(juce::Graphics& g,
                     std::initializer_list<std::pair<const char*, const juce::Component*>> names) const;
    // a stepper of the panel, as every row's (its text against its right edge, the body's height), its tooltip, shown
    void add_stepper(ChoiceStepper& stepper);
    void changed() const
    {
        if (on_changed)
            on_changed();
    }

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
};
} // namespace grms::ui
