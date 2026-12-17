// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A card of the conductor: a section of the piece (models/section.hpp), set with no menu to open (Anthony,
// 16/12/2026). Its name (a double click renames it), its bars, signature and repeats each chosen in place
// (app/widgets/choice_stepper.hpp), a button that duplicates it and one that removes it; its variants
// (app/widgets/variant_tabs.hpp) and the variant each repeat plays (app/widgets/repeat_order.hpp); a row per
// instrument of the session, the part it plays in the variant shown chosen in place among its parts (or a rest), over
// its miniature. While
// the section plays, a ring fills round the letter of its repeat playing, a dot marks the variant playing and, when it
// is the one shown, a line runs over the miniatures; the sections selected are outlined. While a part is composed, its
// card is outlined, its row tinted, and the rows of the other cards that play the same part too. A card folds to a
// narrow view (Anthony, 16/12/2026): its unfold button, the letter playing in its ring, its name upright. The strip
// it lies in (app/widgets/conductor_strip.hpp) moves it and asks which row a click falls on.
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
#include "app/widgets/repeat_order.hpp"
#include "app/widgets/variant_tabs.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/handpan/pattern.hpp"
#include "models/section.hpp"

namespace grms::ui
{
class SectionCard : public juce::Component, public juce::SettableTooltipClient
{
public:
    // what a row shows: the instrument, the part it plays (`plays`: else it rests) and its name, its fields; whether it is the
    // part composed, here or on another card
    struct Row
    {
        juce::String instrument;
        juce::String part;
        const handpan::Pattern* pattern = nullptr; // lives as long as the session's setup (a hand pan's hits, drawn small)
        int fields = 0;
        const didgeridoo::DidgeridooPart* feel = nullptr; // a didgeridoo's part: its lanes drawn small
        bool plays = false; // a part is played (false: it rests), whatever its kind
        bool composed = false;
        bool picked = false; // the instrument picked: its name lit
    };

    SectionCard();

    std::function<void(const juce::String&)> on_rename;
    std::function<void()> on_duplicate, on_remove, on_fold; // on_fold: folded or unfolded
    // a step (-1, +1) asked through the bars', the signature's or the repeats' choices
    std::function<void(int)> on_bars, on_signature, on_repeats;
    // a step (-1, +1) asked through the parts row `row` may play
    std::function<void(std::size_t, int)> on_part;
    // its variants: one to show, a new one, one copied onto a slot, one removed
    std::function<void(int)> on_show_variant, on_remove_variant;
    std::function<void()> on_add_variant;
    std::function<void(int, int)> on_copy_variant;
    // repeat `repeat` asked to step `step` through the variants
    std::function<void(int, int)> on_order;

    // `rows` those of variant `shown`; `focused`: the card a part of which is composed
    void show(const Section& section, int shown, std::vector<Row> rows, bool selected, bool focused);

    VariantTabs& variants() { return variants_; }
    IconButton& remove_button() { return remove_; }
    RepeatOrder& order() { return order_; }
    // what row `row` says it plays ("rest", or its part's name)
    const juce::String& part_text(std::size_t row) const { return parts_.at(row)->text(); }
    IconButton& fold_button() { return fold_; }
    // the repeat playing (-1: none), its variant, and how far through it (0 to 1)
    void set_playing(int repeat, int variant, double progress);
    bool folded() const { return section_.folded; }

    // the instrument whose row lies at `y` (in the card), or none
    std::optional<std::size_t> row_at(int y) const;

    // the height a card of `rows` instruments asks for
    static int preferred_height(std::size_t rows);
    // the width a card asks for, folded or not
    static int width(bool folded);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the narrow view: the letter playing in its ring under the unfold button, the name upright below
    void paint_folded(juce::Graphics& g);
    // the line of how far the repeat shown has played, over a miniature
    void paint_progress(juce::Graphics& g, juce::Rectangle<float> area, bool playing) const;
    // a didgeridoo's part: its seven lanes small, the part looped along the card's bar
    void paint_lanes(juce::Graphics& g, juce::Rectangle<float> area, const didgeridoo::DidgeridooPart& part) const;

    NameLabel name_;
    IconButton fold_, duplicate_, remove_;
    ChoiceStepper bars_, signature_, repeats_;
    VariantTabs variants_;
    RepeatOrder order_;
    std::vector<std::unique_ptr<ChoiceStepper>> parts_;
    Section section_;
    std::vector<Row> rows_;
    int shown_ = 0, playing_repeat_ = -1, playing_variant_ = -1;
    bool selected_ = false, focused_ = false;
    double progress_ = 0.0;
};
} // namespace grms::ui
