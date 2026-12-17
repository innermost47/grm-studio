// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's card in the column beside the room (Anthony, 16/12/2026): their name (a double click renames it), seated
// or standing (chosen in place, app/widgets/choice_stepper.hpp), how high their stand stands (every instrument on a
// stand raised or lowered together), a button that takes them away; a row per instrument
// of their stand (its name renamed by a double click, its scale chosen in place, or what tells it apart written when
// its kind has no choice there (a didgeridoo's bore), a button that takes it away; a click
// picks it for
// the panel under the cards, the one picked tinted; one the machine does not play dimmed); a button for each kind of
// the catalogue that adds one, disabled when the player's body or the room cannot take one, the reason written under
// the buttons. The column it lies in (app/widgets/stand_column.hpp) says what it shows and does what it asks.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/icon_button.hpp"
#include "app/widgets/name_label.hpp"

namespace grms::ui
{
class PlayerCard : public juce::Component
{
public:
    // an instrument of the stand as its row shows it
    struct Row
    {
        juce::String name;
        juce::String scale; // its choice (a hand pan's scale), or what tells it apart (a didgeridoo's bore)
        bool picked = false;
        bool played = true; // false: kept in the project, not played on this machine
        bool steps = true;  // false: `scale` only written, nothing to step through
    };

    // a kind of instrument its button adds
    struct Offer
    {
        juce::String kind;    // "Hand pan"
        juce::String refusal; // why it cannot (empty: it can)
    };

    // what the card shows
    struct Shown
    {
        juce::String name;
        juce::String posture;
        juce::String stand; // how high their stand stands ("stand 0.87 m"), empty when it holds nothing on a stand
        bool removable = true; // false: the last player
        std::vector<Row> rows;
        std::vector<Offer> offers; // one button each, in the catalogue's order
    };

    PlayerCard();

    std::function<void(const juce::String&)> on_rename;
    std::function<void(int)> on_posture; // a step (-1, +1) through seated and standing
    std::function<void(int)> on_stand;   // the whole stand a step (-1, +1) lower or higher
    std::function<void()> on_remove;
    std::function<void(std::size_t)> on_add; // the kind of offer `offer` added
    // row `row` picked, taken away, renamed
    std::function<void(std::size_t)> on_pick, on_remove_instrument;
    std::function<void(std::size_t, const juce::String&)> on_rename_instrument;
    // a step (-1, +1) through the scales of row `row`
    std::function<void(std::size_t, int)> on_scale;

    void show(Shown shown);

    // the height a card of `rows` instruments asks for, with the reasons of `refused` buttons disabled
    static int preferred_height(std::size_t rows, std::size_t refused);
    // the height what it shows asks for
    int wanted_height() const { return preferred_height(shown_.rows.size(), refused()); }
    const Shown& shown() const { return shown_; }

    IconButton& remove_button() { return remove_; }
    juce::TextButton& add_button(std::size_t offer) { return *adds_.at(offer); }
    ChoiceStepper& posture() { return posture_; }
    ChoiceStepper& stand() { return stand_; }
    NameLabel& name() { return name_; }
    NameLabel& name(std::size_t row) { return *names_.at(row); }
    // row `row`'s scale and the button that takes its instrument away
    ChoiceStepper& scale(std::size_t row) { return *scales_.at(row); }
    IconButton& remove_button(std::size_t row) { return *removes_.at(row); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    // the row under `y` (in the card), if any
    std::optional<std::size_t> row_at(int y) const;
    // how many of its buttons are disabled
    std::size_t refused() const;
    juce::Rectangle<int> row_area(std::size_t row) const;

    NameLabel name_;
    ChoiceStepper posture_;
    ChoiceStepper stand_;
    IconButton remove_;
    std::vector<std::unique_ptr<NameLabel>> names_;
    std::vector<std::unique_ptr<ChoiceStepper>> scales_;
    std::vector<std::unique_ptr<IconButton>> removes_;
    std::vector<std::unique_ptr<juce::TextButton>> adds_;
    Shown shown_;
};
} // namespace grms::ui
