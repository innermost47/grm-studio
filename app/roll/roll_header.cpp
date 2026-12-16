// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_header.hpp"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include "app/style/typefaces.hpp"
#include "app/widgets/instrument_name.hpp"
#include "app/widgets/music_text.hpp"
#include "app/widgets/removal_question.hpp"
#include "constants/parts.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/section.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/variant_editor.hpp"
#include "session/parts/part_list_editor.hpp"

namespace grms::ui
{
RollHeader::RollHeader(StudioAudio& audio)
    : audio_(audio), back_("Back to the room (Esc)", Icon::close), new_part_("A new part, played here", Icon::add),
      duplicate_("A copy of this part, played here", Icon::duplicate), remove_("Remove this part", Icon::remove)
{
    title_.setFont(Typefaces::get().strong(typography::BODY));
    title_.setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    parts_.setEditableText(true);
    parts_.setTooltip("The part composed; type over its name to rename it");
    bars_.setTooltip("The part's bars");
    signature_.setTooltip("The part's signature");
    solo_.setButtonText("Solo");
    solo_.setTooltip("Hear this hand pan alone, or with the whole card");
    left_handed_.setButtonText("Left-handed");
    left_handed_.setTooltip("Mirror the roll; the player leads with the left hand");
    for (const int b : conductor::BAR_CHOICES)
        bars_.addItem(MusicText::bars(b), b);
    for (std::size_t s = 0; s < std::size(parts::SIGNATURES); ++s)
        signature_.addItem(MusicText::signature({parts::SIGNATURES[s][0], parts::SIGNATURES[s][1]}),
                           static_cast<int>(s) + 1);
    for (juce::Component* c : std::initializer_list<juce::Component*>{&back_, &title_, &parts_, &new_part_, &duplicate_,
                                                                       &remove_, &bars_, &signature_, &solo_,
                                                                       &left_handed_})
    {
        c->setWantsKeyboardFocus(c == &parts_);
        c->setMouseClickGrabsKeyboardFocus(c == &parts_);
        addAndMakeVisible(c);
    }

    back_.onClick = [this] {
        if (on_back)
            on_back();
    };
    new_part_.onClick = [this] {
        const int part = part_;
        set_parts([&](std::vector<handpan::HandPanPart>& parts, Conductor& conductor) {
            const bool any = part >= 0 && part < static_cast<int>(parts.size());
            const TimeSignature signature =
                any ? parts[static_cast<std::size_t>(part)].pattern.signature
                    : (section_ >= 0 && section_ < static_cast<int>(conductor.sections.size())
                           ? conductor.sections[static_cast<std::size_t>(section_)].signature
                           : TimeSignature{});
            return PartListEditor::add(parts, signature);
        });
    };
    duplicate_.onClick = [this] {
        const int part = part_;
        set_parts([&](std::vector<handpan::HandPanPart>& parts, Conductor&) { return PartListEditor::duplicate(parts, part); });
    };
    remove_.onClick = [this] {
        const int part = part_;
        const std::size_t instrument = instrument_;
        RemovalQuestion::ask(*this, "Remove the part " + parts_.getText() + "? The cards that play it rest instead.",
                             [this, part, instrument] {
                                 set_parts([&](std::vector<handpan::HandPanPart>& parts, Conductor& conductor) {
                                     PartListEditor::remove(parts, conductor, instrument, part);
                                     return parts.empty() ? Section::NO_PART
                                                          : std::min(part, static_cast<int>(parts.size()) - 1);
                                 });
                             });
    };
    solo_.onClick = [this] {
        if (on_solo)
            on_solo(solo_.getToggleState());
    };
    parts_.onChange = [this] { choose_part(); };
    bars_.onChange = [this] {
        const int bars = bars_.getSelectedId();
        if (bars > 0 && on_change)
            on_change([bars](handpan::Pattern& p) { handpan::PatternEditor::set_bars(p, bars); });
    };
    signature_.onChange = [this] {
        const int chosen = signature_.getSelectedId() - 1;
        if (chosen < 0 || !on_change)
            return;
        const TimeSignature signature{parts::SIGNATURES[chosen][0], parts::SIGNATURES[chosen][1]};
        on_change([signature](handpan::Pattern& p) { handpan::PatternEditor::set_signature(p, signature); });
    };
    left_handed_.onClick = [this] {
        StudioSession* session = audio_.session();
        if (session == nullptr || instrument_ >= session->setup().project.hand_pans.size())
            return;
        const std::size_t player = session->setup().project.hand_pans[instrument_].player;
        PlayerHands hands = session->setup().project.players.at(player).hands;
        hands.handedness = left_handed_.getToggleState() ? Handedness::left_handed : Handedness::right_handed;
        session->set_player(player, hands);
        if (on_changed)
            on_changed();
    };
}

void RollHeader::show(std::size_t instrument, int section, int variant, int part, bool solo)
{
    instrument_ = instrument;
    section_ = section;
    variant_ = variant;
    part_ = part;
    solo_.setToggleState(solo, juce::dontSendNotification);
    parts_.clear(juce::dontSendNotification);
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size())
        return;
    const handpan::PlacedHandPan& pan = session->setup().project.hand_pans[instrument];
    const std::vector<Section>& sections = session->setup().project.conductor.sections;
    juce::String card;
    if (section >= 0 && section < static_cast<int>(sections.size()))
    {
        const Section& composed = sections[static_cast<std::size_t>(section)];
        card = juce::String(composed.name) +
               (composed.variant_count() > 1 ? " " + juce::String(VariantEditor::letter(variant)) : juce::String()) +
               juce::String::fromUTF8("  \xc2\xb7  ");
    }
    title_.setText(card + InstrumentName::of(pan), juce::dontSendNotification);
    for (std::size_t p = 0; p < pan.parts.size(); ++p)
        parts_.addItem(juce::String(pan.parts[p].name), static_cast<int>(p) + 1);
    const bool shown = part >= 0 && part < static_cast<int>(pan.parts.size());
    parts_.setSelectedId(shown ? part + 1 : 0, juce::dontSendNotification);
    bars_.setEnabled(shown);
    signature_.setEnabled(shown);
    duplicate_.setEnabled(shown);
    remove_.setEnabled(shown);
    if (shown)
    {
        const handpan::Pattern& pattern = pan.parts[static_cast<std::size_t>(part)].pattern;
        bars_.setSelectedId(pattern.bars, juce::dontSendNotification);
        int signature = 0;
        for (std::size_t s = 0; s < std::size(parts::SIGNATURES); ++s)
            if (TimeSignature{parts::SIGNATURES[s][0], parts::SIGNATURES[s][1]} == pattern.signature)
                signature = static_cast<int>(s) + 1;
        signature_.setSelectedId(signature, juce::dontSendNotification);
    }
    left_handed_.setToggleState(session->setup().project.players.at(pan.player).hands.handedness == Handedness::left_handed,
                                juce::dontSendNotification);
}

void RollHeader::choose_part()
{
    const int chosen = parts_.getSelectedId() - 1;
    if (chosen >= 0)
    {
        if (chosen != part_)
            set_parts([chosen](std::vector<handpan::HandPanPart>&, Conductor&) { return chosen; });
        return;
    }
    // the name typed over the part's
    const std::string name = parts_.getText().trim().toStdString();
    const int renamed = part_;
    set_parts([&](std::vector<handpan::HandPanPart>& parts, Conductor&) {
        PartListEditor::rename(parts, renamed, name);
        return renamed;
    });
}

void RollHeader::set_parts(const std::function<int(std::vector<handpan::HandPanPart>&, Conductor&)>& edit)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument_ >= session->setup().project.hand_pans.size())
        return;
    std::vector<handpan::HandPanPart> parts = session->setup().project.hand_pans[instrument_].parts;
    Conductor conductor = session->setup().project.conductor;
    const int shown = edit(parts, conductor);
    ConductorEditor::set_part(conductor, section_, instrument_, shown, variant_); // the card plays the part composed
    if (conductor != session->setup().project.conductor)
        session->set_conductor(conductor);
    session->set_parts(instrument_, parts);
    if (on_changed)
        on_changed();
    if (on_part)
        on_part(shown);
    show(instrument_, section_, variant_, shown, solo_.getToggleState());
}

void RollHeader::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(colours::LINE));
    g.fillRect(getLocalBounds().removeFromBottom(static_cast<int>(borders::HAIRLINE)));
}

void RollHeader::resized()
{
    juce::Rectangle<int> area = getLocalBounds().reduced(spacing::XL, 0);
    const auto row = [&](juce::Component& c, int width, int height) {
        c.setBounds(area.removeFromLeft(width).withSizeKeepingCentre(width, height));
        area.removeFromLeft(spacing::MD);
    };
    left_handed_.setBounds(area.removeFromRight(roll::SWITCH_WIDTH).withSizeKeepingCentre(roll::SWITCH_WIDTH,
                                                                                          dimensions::BUTTON_HEIGHT));
    area.removeFromRight(spacing::MD);
    solo_.setBounds(area.removeFromRight(roll::SOLO_WIDTH).withSizeKeepingCentre(roll::SOLO_WIDTH,
                                                                                 dimensions::BUTTON_HEIGHT));
    row(back_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    row(title_, roll::NAME_WIDTH, dimensions::BUTTON_HEIGHT);
    row(parts_, roll::NAME_WIDTH, dimensions::BUTTON_HEIGHT);
    row(new_part_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    row(duplicate_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    row(remove_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    area.removeFromLeft(spacing::XL);
    row(bars_, roll::CHOICE_WIDTH, dimensions::BUTTON_HEIGHT);
    row(signature_, roll::CHOICE_WIDTH, dimensions::BUTTON_HEIGHT);
}
} // namespace grms::ui
