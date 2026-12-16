// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The players of the session in the column beside the room (Anthony, 16/12/2026): a card each
// (app/widgets/player_card.hpp), one under the other in a view that scrolls, and a button that adds a player beside
// the others. What a card asks is done on the session's stand (session/studio_session.hpp), each change a step of the
// studio's one history; the instrument picked on a card is the one the panel under the column shows.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/player_card.hpp"

namespace grms::ui
{
class StandColumn : public juce::Component
{
public:
    explicit StandColumn(StudioAudio& audio);

    // the stand changed: every part of the studio reads the session again
    std::function<void()> on_changed;
    // an instrument picked (its index in the project)
    std::function<void(std::size_t)> on_pick;

    // what is shown read again from the session
    void refresh();

    // the instrument picked, kept within the project's
    std::size_t picked() const { return picked_; }
    void pick(std::size_t instrument);

    PlayerCard* card(std::size_t player) { return player < cards_.size() ? cards_[player].get() : nullptr; }
    juce::TextButton& add_player() { return add_player_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // what card `player` asks, done on the session
    void wire(std::size_t player);
    // the project index of row `row` of `player`'s card
    std::optional<std::size_t> instrument_of(std::size_t player, std::size_t row) const;
    // a change of the stand made: the session read again everywhere
    void changed();
    void lay_out();
    // within its margins
    juce::Rectangle<int> inner_bounds() const;

    StudioAudio& audio_;
    juce::Viewport view_;
    juce::Component content_;
    std::vector<std::unique_ptr<PlayerCard>> cards_;
    juce::TextButton add_player_;
    std::size_t picked_ = 0;
};
} // namespace grms::ui
