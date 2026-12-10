// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor's cards in a row (app/widgets/section_card.hpp), the piece read from left to right, and the button that
// adds a section at the end. A card dragged along the row is moved there; a click selects it (with shift, the cards
// between too), a click on an instrument's row chooses the part it plays there, or that it rests, or a new part. Its
// menu sets its bars, signature and repeats, duplicates it, loops it, removes it. Each change is made to the session's
// conductor (session/conductor/conductor_editor.hpp), which plays it from the next block. The section playing is lit,
// read every frame.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/icon_button.hpp"
#include "app/widgets/section_card.hpp"
#include "models/conductor.hpp"

namespace grms::ui
{
class ConductorStrip : public juce::Component
{
public:
    explicit ConductorStrip(StudioAudio& audio);

    // called when a part is asked to be composed: (instrument, part)
    std::function<void(std::size_t, int)> on_compose;

    // the session opened or changed: the cards read it again
    void refresh();

    // a frame of the display (VBlankAttachment; also for a strip drawn without a display)
    void advance(double seconds);

    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    // `change` made to the session's conductor, the cards shown again
    void edit(const std::function<void(Conductor&)>& change);
    void card_menu(int card);
    void part_menu(int card, std::size_t instrument);
    void layout();
    int card_of(const juce::Component* component) const;
    int slot_at(int x) const;

    StudioAudio& audio_;
    juce::Viewport viewport_;
    juce::Component content_;
    std::vector<std::unique_ptr<SectionCard>> cards_;
    IconButton add_;
    int pressed_ = -1, target_ = -1, grab_ = 0;
    bool dragging_ = false;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
