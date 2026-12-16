// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/conductor_strip.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "app/widgets/instrument_name.hpp"
#include "constants/parts.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "models/listening.hpp"
#include "models/now_playing.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/song_compiler.hpp"
#include "session/conductor/variant_editor.hpp"
#include "session/parts/part_list_editor.hpp"

namespace grms::ui
{
namespace
{
// the choice `step` away from the one at `at` among `count`, held within them
std::size_t stepped(std::size_t count, std::size_t at, int step)
{
    const auto to = static_cast<long long>(at) + step;
    return static_cast<std::size_t>(std::clamp(to, 0LL, static_cast<long long>(count) - 1));
}

// where `value` is among `choices` (the first not below it)
template <class Choices>
std::size_t place_of(const Choices& choices, int value)
{
    const auto at = std::find_if(std::begin(choices), std::end(choices), [&](int c) { return c >= value; });
    return static_cast<std::size_t>(std::distance(std::begin(choices), at == std::end(choices) ? at - 1 : at));
}
} // namespace

ConductorStrip::ConductorStrip(StudioAudio& audio)
    : audio_(audio), add_("Add a section", Icon::add), frames_(this, [this](double seconds) { advance(seconds); })
{
    viewport_.setViewedComponent(&content_, false);
    viewport_.setScrollBarsShown(true, true); // cards taller than the area, or more than it holds
    viewport_.setScrollBarThickness(spacing::MD);
    addAndMakeVisible(viewport_);
    content_.addAndMakeVisible(add_);
    add_.onClick = [this] {
        edit([](Conductor& c) {
            Section section;
            section.name = ConductorEditor::next_name(c);
            section.bars = conductor::SECTION_BARS_DEFAULT;
            ConductorEditor::add(c, section);
        });
    };
}

void ConductorStrip::set_composing(std::optional<std::size_t> instrument)
{
    composing_ = instrument;
    refresh();
}

void ConductorStrip::set_picked(std::size_t instrument)
{
    if (instrument == picked_)
        return;
    picked_ = instrument;
    refresh();
}

SectionCard* ConductorStrip::card(int section)
{
    return section >= 0 && section < static_cast<int>(cards_.size()) ? cards_[static_cast<std::size_t>(section)].get()
                                                                      : nullptr;
}

void ConductorStrip::refresh()
{
    StudioSession* session = audio_.session();
    const std::size_t count = session != nullptr ? session->setup().project.conductor.sections.size() : 0;
    while (cards_.size() > count)
        cards_.pop_back();
    while (cards_.size() < count)
    {
        auto card = std::make_unique<SectionCard>();
        card->addMouseListener(this, true);
        content_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
        wire(static_cast<int>(cards_.size()) - 1);
    }
    if (session != nullptr)
    {
        const StudioSetup& setup = session->setup();
        const Conductor& c = setup.project.conductor;
        const int listened = composing_ ? session->listening().section : Listening::PIECE;
        shown_.resize(count, 0);
        if (listened >= 0 && listened < static_cast<int>(count))
            shown_[static_cast<std::size_t>(listened)] = std::max(0, session->listening().variant);
        const int composed = listened >= 0 && listened < static_cast<int>(count)
                                 ? c.sections[static_cast<std::size_t>(listened)].part_of(
                                       *composing_, shown_[static_cast<std::size_t>(listened)])
                                 : Section::NO_PART;
        for (std::size_t i = 0; i < count; ++i)
        {
            const Section& section = c.sections[i];
            int& shown = shown_[i];
            shown = std::clamp(shown, 0, section.variant_count() - 1);
            std::vector<SectionCard::Row> rows;
            for (std::size_t p = 0; p < setup.project.hand_pans.size(); ++p)
            {
                const handpan::PlacedHandPan& pan = setup.project.hand_pans[p];
                SectionCard::Row row{InstrumentName::of(pan), {}, nullptr, static_cast<int>(pan.settings.notes.size())};
                const int part = section.part_of(p, shown);
                if (part >= 0 && part < static_cast<int>(pan.parts.size()))
                {
                    row.part = juce::String(pan.parts[static_cast<std::size_t>(part)].name);
                    row.pattern = &pan.parts[static_cast<std::size_t>(part)].pattern;
                }
                row.composed = composing_ && p == *composing_ && composed >= 0 && section.plays(p, composed);
                row.picked = p == picked_;
                rows.push_back(row);
            }
            const int index = static_cast<int>(i);
            cards_[i]->show(section, shown, std::move(rows), index >= c.selected_first && index <= c.selected_last,
                            index == listened);
        }
    }
    layout();
}

void ConductorStrip::wire(int index)
{
    SectionCard& card = *cards_[static_cast<std::size_t>(index)];
    card.on_rename = [this, index](const juce::String& name) {
        edit([&](Conductor& c) { ConductorEditor::rename(c, index, name.toStdString()); });
    };
    card.on_fold = [this, index] {
        edit([&](Conductor& c) {
            Section& section = c.sections[static_cast<std::size_t>(index)];
            section.folded = !section.folded;
        });
    };
    card.on_duplicate = [this, index] {
        edit([&](Conductor& c) { ConductorEditor::duplicate(c, index); },
             [index](int listened) { return ConductorEditor::after_insert(listened, index + 1); });
    };
    card.on_remove = [this, index] {
        edit([&](Conductor& c) { ConductorEditor::remove(c, index); },
             [index](int listened) { return ConductorEditor::after_remove(listened, index); });
    };
    card.on_bars = [this, index](int step) {
        edit([&](Conductor& c) {
            const int bars = c.sections[static_cast<std::size_t>(index)].bars;
            ConductorEditor::set_bars(c, index,
                                      conductor::BAR_CHOICES[stepped(conductor::BAR_CHOICES.size(),
                                                                     place_of(conductor::BAR_CHOICES, bars), step)]);
        });
    };
    card.on_repeats = [this, index](int step) {
        edit([&](Conductor& c) {
            const int repeats = c.sections[static_cast<std::size_t>(index)].repeats;
            ConductorEditor::set_repeats(
                c, index,
                conductor::REPEAT_CHOICES[stepped(conductor::REPEAT_CHOICES.size(),
                                                  place_of(conductor::REPEAT_CHOICES, repeats), step)]);
        });
    };
    card.on_signature = [this, index](int step) {
        edit([&](Conductor& c) {
            const TimeSignature now = c.sections[static_cast<std::size_t>(index)].signature;
            std::size_t at = 0;
            for (std::size_t s = 0; s < std::size(parts::SIGNATURES); ++s)
                if (TimeSignature{parts::SIGNATURES[s][0], parts::SIGNATURES[s][1]} == now)
                    at = s;
            const std::size_t to = stepped(std::size(parts::SIGNATURES), at, step);
            ConductorEditor::set_signature(c, index, {parts::SIGNATURES[to][0], parts::SIGNATURES[to][1]});
        });
    };
    card.on_part = [this, index](std::size_t instrument, int step) { step_part(index, instrument, step); };
    card.on_show_variant = [this, index](int variant) { show_variant(index, variant); };
    card.on_add_variant = [this, index] {
        int made = -1;
        edit_composition([&](Composition& c) { made = VariantEditor::add(c, index, shown_variant(index)); });
        if (made >= 0)
            show_variant(index, made);
    };
    card.on_copy_variant = [this, index](int from, int to) {
        int made = -1;
        edit_composition([&](Composition& c) { made = VariantEditor::copy(c, index, from, to); });
        if (made >= 0)
            show_variant(index, made);
    };
    card.on_remove_variant = [this, index](int variant) {
        edit([&](Conductor& c) { ConductorEditor::remove_variant(c, index, variant); });
        show_variant(index, std::max(0, variant - 1));
    };
    card.on_order = [this, index](int repeat, int step) {
        edit([&](Conductor& c) {
            const Section& section = c.sections[static_cast<std::size_t>(index)];
            const int count = section.variant_count();
            ConductorEditor::set_order(c, index, repeat, ((section.variant_at(repeat) + step) % count + count) % count);
        });
    };
}

int ConductorStrip::shown_variant(int section) const
{
    return section >= 0 && section < static_cast<int>(shown_.size()) ? shown_[static_cast<std::size_t>(section)] : 0;
}

void ConductorStrip::show_variant(int section, int variant)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || section < 0 || section >= static_cast<int>(shown_.size()))
        return;
    shown_[static_cast<std::size_t>(section)] = variant;
    if (composing_ && session->listening().section == section)
        compose_row(section, *composing_);
    else
        refresh();
}

void ConductorStrip::step_part(int section, std::size_t instrument, int step)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size())
        return;
    const int parts = static_cast<int>(session->setup().project.hand_pans[instrument].parts.size());
    const int variant = shown_variant(section);
    const int now = session->setup().project.conductor.sections[static_cast<std::size_t>(section)].part_of(instrument, variant);
    // the choices: a rest, then each part
    const auto to = static_cast<int>(stepped(static_cast<std::size_t>(parts) + 1, static_cast<std::size_t>(now + 1), step)) - 1;
    edit([&](Conductor& c) { ConductorEditor::set_part(c, section, instrument, to, variant); });
}

void ConductorStrip::compose_row(int section, std::size_t instrument)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size() || section < 0 ||
        section >= static_cast<int>(session->setup().project.conductor.sections.size()))
        return;
    const Section& played = session->setup().project.conductor.sections[static_cast<std::size_t>(section)];
    const int variant = std::clamp(shown_variant(section), 0, played.variant_count() - 1);
    if (played.part_of(instrument, variant) < 0)
        edit_composition([&](Composition& c) {
            const int made = PartListEditor::add(c.parts[instrument], played.signature);
            ConductorEditor::set_part(c.conductor, section, instrument, made, variant);
        });
    if (on_compose)
        on_compose(instrument, section, variant);
}

void ConductorStrip::advance(double)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    const NowPlaying now = session->now_playing();
    const RepeatSpan* playing = now.repeat();
    for (std::size_t i = 0; i < cards_.size(); ++i)
        if (playing != nullptr && playing->section == static_cast<int>(i))
            cards_[i]->set_playing(playing->repeat, playing->variant, now.progress());
        else
            cards_[i]->set_playing(-1, -1, 0.0);
}

void ConductorStrip::resized()
{
    viewport_.setBounds(getLocalBounds());
    layout();
}

void ConductorStrip::layout()
{
    StudioSession* session = audio_.session();
    const std::size_t rows = session != nullptr ? session->setup().project.hand_pans.size() : 0;
    const int height = SectionCard::preferred_height(rows);
    const int gap = dragging_ && pressed_ >= 0
                        ? SectionCard::width(cards_[static_cast<std::size_t>(pressed_)]->folded()) + spacing::MD
                        : 0; // the place the dragged card would take
    int x = 0, slot = 0;
    for (std::size_t i = 0; i < cards_.size(); ++i)
    {
        if (static_cast<int>(i) == pressed_ && dragging_)
            continue; // follows the mouse
        if (dragging_ && slot == target_)
            x += gap;
        const int width = SectionCard::width(cards_[i]->folded());
        cards_[i]->setBounds(x, 0, width, height);
        x += width + spacing::MD;
        ++slot;
    }
    const int end = x + (dragging_ && slot == target_ ? gap : 0);
    add_.setBounds(end, 0, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    content_.setSize(end + dimensions::ICON_BUTTON + spacing::MD, height + spacing::MD);
}

int ConductorStrip::card_of(const juce::Component* component) const
{
    for (std::size_t i = 0; i < cards_.size(); ++i)
        if (component == cards_[i].get() || (component != nullptr && cards_[i]->isParentOf(component)))
            return static_cast<int>(i);
    return -1;
}

int ConductorStrip::slot_at(int x) const
{
    // the others laid one after the other: the dragged card goes before the first whose middle its middle has not
    // passed
    const int dragged = pressed_ >= 0 ? SectionCard::width(cards_[static_cast<std::size_t>(pressed_)]->folded()) : 0;
    const int middle = x + dragged / 2;
    int left = 0, slot = 0;
    for (std::size_t i = 0; i < cards_.size(); ++i)
    {
        if (static_cast<int>(i) == pressed_)
            continue;
        const int width = SectionCard::width(cards_[i]->folded());
        if (middle < left + width / 2)
            return slot;
        left += width + spacing::MD;
        ++slot;
    }
    return slot;
}

void ConductorStrip::mouseDown(const juce::MouseEvent& e)
{
    pressed_ = card_of(e.eventComponent);
    dragging_ = false;
    if (pressed_ >= 0)
        grab_ = e.getEventRelativeTo(cards_[static_cast<std::size_t>(pressed_)].get()).getMouseDownX();
}

void ConductorStrip::mouseDrag(const juce::MouseEvent& e)
{
    if (pressed_ < 0 || (!dragging_ && e.getDistanceFromDragStart() < conductor::DRAG_THRESHOLD))
        return;
    dragging_ = true;
    const int x = e.getEventRelativeTo(&content_).getPosition().x - grab_;
    target_ = slot_at(x);
    SectionCard& card = *cards_[static_cast<std::size_t>(pressed_)];
    card.toFront(false);
    card.setTopLeftPosition(std::max(0, x), 0);
    layout();
}

void ConductorStrip::mouseUp(const juce::MouseEvent& e)
{
    const int card = pressed_;
    const bool dragged = dragging_;
    pressed_ = -1;
    dragging_ = false;
    if (card < 0)
        return;
    if (dragged)
    {
        const int to = target_;
        edit([&](Conductor& c) { ConductorEditor::move(c, card, to); },
             [card, to](int listened) { return ConductorEditor::after_move(listened, card, to); });
        return;
    }
    if (e.eventComponent != cards_[static_cast<std::size_t>(card)].get() || e.getNumberOfClicks() > 1)
        return; // its name, its buttons, its choices; or a double click
    const int y = e.getEventRelativeTo(cards_[static_cast<std::size_t>(card)].get()).getPosition().y;
    const std::optional<std::size_t> row = cards_[static_cast<std::size_t>(card)]->row_at(y);
    if (row && on_pick)
        on_pick(*row);
    if (composing_)
    {
        compose_row(card, row.value_or(*composing_));
        return;
    }
    edit([&](Conductor& c) {
        const int anchor = e.mods.isShiftDown() && c.selected_first >= 0 ? c.selected_first : card;
        ConductorEditor::select(c, anchor, card);
    });
}

void ConductorStrip::mouseDoubleClick(const juce::MouseEvent& e)
{
    const int card = card_of(e.eventComponent);
    if (card < 0 || e.eventComponent != cards_[static_cast<std::size_t>(card)].get())
        return;
    const int y = e.getEventRelativeTo(cards_[static_cast<std::size_t>(card)].get()).getPosition().y;
    if (const std::optional<std::size_t> row = cards_[static_cast<std::size_t>(card)]->row_at(y))
        compose_row(card, *row);
}

void ConductorStrip::edit_composition(const std::function<void(Composition&)>& change)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    Composition c = session->composition();
    change(c);
    session->set_composition(c);
    refresh();
    if (on_changed)
        on_changed();
}

void ConductorStrip::edit(const std::function<void(Conductor&)>& change, const std::function<int(int)>& follow)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    Conductor c = session->setup().project.conductor;
    change(c);
    const int listened = session->listening().section;
    if (follow && listened != Listening::PIECE)
        session->set_conductor(c, follow(listened));
    else
        session->set_conductor(c);
    refresh();
    if (on_changed)
        on_changed();
}
} // namespace grms::ui
