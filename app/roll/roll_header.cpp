// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_header.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "app/style/typefaces.hpp"
#include "app/widgets/choice_steps.hpp"
#include "app/widgets/instrument_name.hpp"
#include "app/widgets/music_text.hpp"
#include "app/widgets/removal_question.hpp"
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
      duplicate_("A copy of this part, played here", Icon::duplicate), remove_("Remove this part", Icon::remove),
      parts_("The part composed: the arrows or the wheel choose another; the pencil renames it"),
      bars_("The part's bars"), signature_("The part's signature")
{
    title_.setFont(Typefaces::get().strong(typography::BODY));
    title_.setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    for (ChoiceStepper* choice : {&parts_, &bars_, &signature_})
        choice->set_text_height(typography::BODY);
    solo_.setButtonText("Solo");
    solo_.setTooltip("Hear this hand pan alone, or with the whole card");
    left_handed_.setButtonText("Left-handed");
    left_handed_.setTooltip("Mirror the roll; the player leads with the left hand");
    for (juce::Component* c : std::initializer_list<juce::Component*>{&back_, &title_, &parts_, &new_part_, &duplicate_,
                                                                       &remove_, &bars_, &signature_, &solo_,
                                                                       &left_handed_})
    {
        c->setWantsKeyboardFocus(false);
        c->setMouseClickGrabsKeyboardFocus(false);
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
        RemovalQuestion::ask(*this, "Remove the part " + parts_.text() + "? The cards that play it rest instead.",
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
    parts_.on_step = [this](int step) {
        StudioSession* session = audio_.session();
        if (session == nullptr || instrument_ >= session->setup().project.hand_pans.size() || part_ < 0)
            return;
        const std::size_t count = session->setup().project.hand_pans[instrument_].parts.size();
        const auto chosen = static_cast<int>(ChoiceSteps::stepped(count, static_cast<std::size_t>(part_), step));
        if (chosen != part_)
            set_parts([chosen](std::vector<handpan::HandPanPart>&, Conductor&) { return chosen; });
    };
    parts_.on_rename = [this](const juce::String& typed) {
        const std::string name = typed.toStdString();
        const int renamed = part_;
        set_parts([&](std::vector<handpan::HandPanPart>& parts, Conductor&) {
            PartListEditor::rename(parts, renamed, name);
            return renamed;
        });
    };
    bars_.on_step = [this](int step) {
        const handpan::Pattern* shown = pattern();
        if (shown == nullptr || !on_change)
            return;
        const int bars = ChoiceSteps::stepped(conductor::BAR_CHOICES, shown->bars, step);
        if (bars != shown->bars)
            on_change([bars](handpan::Pattern& p) { handpan::PatternEditor::set_bars(p, bars); });
    };
    signature_.on_step = [this](int step) {
        const handpan::Pattern* shown = pattern();
        if (shown == nullptr || !on_change)
            return;
        const TimeSignature signature = ChoiceSteps::stepped(shown->signature, step);
        if (!(signature == shown->signature))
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
    const handpan::Pattern* shown = pattern();
    parts_.show(shown != nullptr ? juce::String(pan.parts[static_cast<std::size_t>(part)].name) : juce::String("rest"),
                shown == nullptr);
    bars_.show(shown != nullptr ? MusicText::bars(shown->bars) : juce::String(), shown == nullptr);
    signature_.show(shown != nullptr ? MusicText::signature(shown->signature) : juce::String(), shown == nullptr);
    for (juce::Component* c : std::initializer_list<juce::Component*>{&parts_, &bars_, &signature_, &duplicate_, &remove_})
        c->setEnabled(shown != nullptr);
    resized(); // the steppers as wide as what they show
    left_handed_.setToggleState(session->setup().project.players.at(pan.player).hands.handedness == Handedness::left_handed,
                                juce::dontSendNotification);
}

const handpan::Pattern* RollHeader::pattern() const
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument_ >= session->setup().project.hand_pans.size())
        return nullptr;
    const std::vector<handpan::HandPanPart>& parts = session->setup().project.hand_pans[instrument_].parts;
    return part_ >= 0 && part_ < static_cast<int>(parts.size()) ? &parts[static_cast<std::size_t>(part_)].pattern
                                                                : nullptr;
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
    row(parts_, std::max(roll::CHOICE_WIDTH, parts_.preferred_width()), dimensions::BUTTON_HEIGHT);
    row(new_part_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    row(duplicate_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    row(remove_, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    area.removeFromLeft(spacing::XL);
    row(bars_, bars_.preferred_width(), dimensions::BUTTON_HEIGHT);
    row(signature_, signature_.preferred_width(), dimensions::BUTTON_HEIGHT);
}
} // namespace grms::ui
