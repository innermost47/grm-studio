// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor's cards in a row (app/widgets/section_card.hpp), the piece read from left to right, and the button that
// adds a section at the end. No menu to open (Anthony, 16/12/2026): a card dragged along the row is moved there; a
// click selects it (with shift, the cards between too); its bars, signature, repeats and the part of each row are
// chosen in place (an instrument with no part yet given a blank one by its arrows), as are its variants and the variant
// each repeat plays; a double click on a row composes its part in the variant shown (a new one on a rest), a click on a
// row picks its instrument (its name lit on every card). While a part is composed, a click on a card composes the same
// instrument's part there, a click on a row that instrument's. Each change is made to the session's conductor
// (session/conductor/conductor_editor.hpp), which plays it from the next block; the section listened to follows its
// card when cards move. The repeat playing is shown on its card, read every frame. A card folds to a narrow view and
// back (no step of the undo). The cards scroll both ways: more of them than the width holds, or taller (an instrument a
// row) than the height.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/icon_button.hpp"
#include "app/widgets/section_card.hpp"
#include "models/composition.hpp"
#include "models/conductor.hpp"

namespace grms::ui
{
class ConductorStrip : public juce::Component
{
public:
    explicit ConductorStrip(StudioAudio& audio);

    // a part asked to be composed: (instrument, section, variant)
    std::function<void(std::size_t, int, int)> on_compose;
    // the conductor or the parts changed from a card
    std::function<void()> on_changed;
    // an instrument picked by a click on one of its rows (its index in the project)
    std::function<void(std::size_t)> on_pick;

    // the instrument picked, its rows lit
    void set_picked(std::size_t instrument);

    // the instrument whose part is composed in the section listened to (none: nothing composed)
    void set_composing(std::optional<std::size_t> instrument);

    // the session opened or changed: the cards read it again
    void refresh();

    // a frame of the display (VBlankAttachment; also for a strip drawn without a display)
    void advance(double seconds);

    // the card of section `section` (tests)
    SectionCard* card(int section);

    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    // the part of `instrument` on the variant shown of section `section` composed, a new one made there on a rest
    void compose_row(int section, std::size_t instrument);

    // the variant section `section` shows
    int shown_variant(int section) const;

    // `change` made to what is composed (the conductor and the parts together), the cards shown again
    void edit_composition(const std::function<void(Composition&)>& change);

private:
    // `change` made to the session's conductor, the section listened to followed by `follow` (none: it stays), the
    // cards shown again
    void edit(const std::function<void(Conductor&)>& change, const std::function<int(int)>& follow = {});
    // section `section` shows its variant `variant` (and composes it, while it is the card composed)
    void show_variant(int section, int variant);
    void wire(int index);
    void step_part(int section, std::size_t instrument, int step);
    // a blank part made for `instrument`, played by `section`'s `variant` (one step of the history)
    void give_blank_part(int section, std::size_t instrument, int variant);
    void layout();
    int card_of(const juce::Component* component) const;
    // the slot a card dragged to `x` (its left edge) takes among the others
    int slot_at(int x) const;

    StudioAudio& audio_;
    juce::Viewport viewport_;
    juce::Component content_;
    std::vector<std::unique_ptr<SectionCard>> cards_;
    IconButton add_;
    std::optional<std::size_t> composing_;
    std::size_t picked_ = 0;
    std::vector<int> shown_; // the variant each card shows
    int pressed_ = -1, target_ = -1, grab_ = 0;
    bool dragging_ = false;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
