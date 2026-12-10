// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/conductor_strip.hpp"

#include <algorithm>
#include <cmath>

#include "constants/parts.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/song_compiler.hpp"

namespace grms::ui
{
namespace
{
// the menus' item ids: one range per choice
constexpr int REST = 1, NEW_PART = 2, EDIT_PART = 3, DUPLICATE = 10, LOOP = 11, REMOVE = 12;
constexpr int PART = 100, BARS = 1000, SIGNATURE = 2000, REPEATS = 3000;

juce::String instrument_name(const handpan::PlacedHandPan& pan, std::size_t index)
{
    const std::string scale = handpan::ScaleFinder::name(pan.settings.notes);
    const juce::String name = "Hand pan " + juce::String(index + 1);
    return scale.empty() ? name : name + juce::String::fromUTF8(" \xc2\xb7 ") + juce::String(scale);
}
} // namespace

ConductorStrip::ConductorStrip(StudioAudio& audio)
    : audio_(audio), add_("Add a section", Icon::add), frames_(this, [this](double seconds) { advance(seconds); })
{
    viewport_.setViewedComponent(&content_, false);
    viewport_.setScrollBarsShown(false, true);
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

void ConductorStrip::refresh()
{
    StudioSession* session = audio_.session();
    const std::size_t count = session != nullptr ? session->setup().conductor.sections.size() : 0;
    while (cards_.size() > count)
        cards_.pop_back();
    while (cards_.size() < count)
    {
        auto card = std::make_unique<SectionCard>();
        card->addMouseListener(this, true);
        content_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
    }
    if (session != nullptr)
    {
        const StudioSetup& setup = session->setup();
        const Conductor& c = setup.conductor;
        for (std::size_t i = 0; i < count; ++i)
        {
            const Section& section = c.sections[i];
            std::vector<SectionCard::Row> rows;
            for (std::size_t p = 0; p < setup.hand_pans.size(); ++p)
            {
                const handpan::PlacedHandPan& pan = setup.hand_pans[p];
                SectionCard::Row row{instrument_name(pan, p), {}, nullptr, static_cast<int>(pan.settings.notes.size())};
                const int part = section.part_of(p);
                if (part >= 0 && part < static_cast<int>(pan.parts.size()))
                {
                    row.part = juce::String(pan.parts[static_cast<std::size_t>(part)].name);
                    row.pattern = &pan.parts[static_cast<std::size_t>(part)].pattern;
                }
                rows.push_back(row);
            }
            const int index = static_cast<int>(i);
            cards_[i]->show(section, std::move(rows), index >= c.selected_first && index <= c.selected_last);
            cards_[i]->on_menu = [this, index] { card_menu(index); };
            cards_[i]->on_rename = [this, index](const juce::String& name) {
                edit([&](Conductor& edited) { ConductorEditor::rename(edited, index, name.toStdString()); });
            };
        }
    }
    layout();
}

void ConductorStrip::advance(double)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    const Conductor& c = session->setup().conductor;
    const std::vector<SectionSpan> spans = SongCompiler::spans(c);
    const bool playing = session->transport().shown_playing();
    const double place = SongCompiler::song_place(c, spans, session->transport().shown_beat());
    const int at = SongCompiler::section_at(spans, place);
    for (std::size_t i = 0; i < cards_.size() && i < spans.size(); ++i)
    {
        const bool lit = playing && static_cast<int>(i) == at;
        const double progress = lit && spans[i].length > 0.0 ? (place - spans[i].start) / spans[i].length : 0.0;
        cards_[i]->set_playing(lit, progress);
    }
}

void ConductorStrip::resized()
{
    viewport_.setBounds(getLocalBounds());
    layout();
}

void ConductorStrip::layout()
{
    StudioSession* session = audio_.session();
    const std::size_t rows = session != nullptr ? session->setup().hand_pans.size() : 0;
    const int height = std::min(SectionCard::preferred_height(rows), std::max(0, getHeight() - spacing::MD));
    const int step = conductor::CARD_WIDTH + spacing::MD;
    int slot = 0;
    for (std::size_t i = 0; i < cards_.size(); ++i)
    {
        if (static_cast<int>(i) == pressed_ && dragging_)
            continue; // follows the mouse
        if (dragging_ && slot == target_)
            ++slot; // the place the dragged card would take
        cards_[i]->setBounds(slot * step, 0, conductor::CARD_WIDTH, height);
        ++slot;
    }
    const int end = static_cast<int>(cards_.size()) * step;
    add_.setBounds(end, 0, dimensions::ICON_BUTTON, dimensions::ICON_BUTTON);
    content_.setSize(end + dimensions::ICON_BUTTON + spacing::MD, height);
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
    const int step = conductor::CARD_WIDTH + spacing::MD;
    return std::clamp((x + step / 2) / step, 0, std::max(0, static_cast<int>(cards_.size()) - 1));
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
        edit([&](Conductor& c) { ConductorEditor::move(c, card, to); });
        return;
    }
    if (e.eventComponent != cards_[static_cast<std::size_t>(card)].get())
        return; // its name or its menu button
    const int y = e.getEventRelativeTo(cards_[static_cast<std::size_t>(card)].get()).getPosition().y;
    if (const std::optional<std::size_t> row = cards_[static_cast<std::size_t>(card)]->row_at(y))
    {
        part_menu(card, *row);
        return;
    }
    edit([&](Conductor& c) {
        const int anchor = e.mods.isShiftDown() && c.selected_first >= 0 ? c.selected_first : card;
        ConductorEditor::select(c, anchor, card);
    });
}

void ConductorStrip::edit(const std::function<void(Conductor&)>& change)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    Conductor c = session->setup().conductor;
    change(c);
    session->set_conductor(c);
    refresh();
}

void ConductorStrip::card_menu(int card)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || card < 0 || card >= static_cast<int>(cards_.size()))
        return;
    const Conductor& c = session->setup().conductor;
    const Section& section = c.sections[static_cast<std::size_t>(card)];
    juce::PopupMenu bars, signatures, repeats, menu;
    for (const int b : conductor::BAR_CHOICES)
        bars.addItem(BARS + b, juce::String(b), true, section.bars == b);
    for (std::size_t s = 0; s < std::size(parts::SIGNATURES); ++s)
    {
        const TimeSignature signature{parts::SIGNATURES[s][0], parts::SIGNATURES[s][1]};
        signatures.addItem(SIGNATURE + static_cast<int>(s),
                           juce::String(signature.numerator) + "/" + juce::String(signature.denominator), true,
                           section.signature == signature);
    }
    for (const int r : conductor::REPEAT_CHOICES)
        repeats.addItem(REPEATS + r, juce::String::fromUTF8("\xc3\x97") + juce::String(r), true, section.repeats == r);
    menu.addSubMenu("Bars", bars);
    menu.addSubMenu("Signature", signatures);
    menu.addSubMenu("Repeats", repeats);
    menu.addSeparator();
    const bool looped = c.loop && c.selected_first == card && c.selected_last == card;
    menu.addItem(LOOP, "Loop this section", true, looped);
    menu.addItem(DUPLICATE, "Duplicate");
    menu.addItem(REMOVE, "Remove");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(cards_[static_cast<std::size_t>(card)].get()),
                       [this, card, looped](int id) {
                           if (id == 0)
                               return;
                           edit([&](Conductor& edited) {
                               if (id >= REPEATS)
                                   ConductorEditor::set_repeats(edited, card, id - REPEATS);
                               else if (id >= SIGNATURE)
                               {
                                   const auto s = static_cast<std::size_t>(id - SIGNATURE);
                                   ConductorEditor::set_signature(edited, card,
                                                                  {parts::SIGNATURES[s][0], parts::SIGNATURES[s][1]});
                               }
                               else if (id >= BARS)
                                   ConductorEditor::set_bars(edited, card, id - BARS);
                               else if (id == LOOP)
                               {
                                   ConductorEditor::select(edited, card, card);
                                   ConductorEditor::set_loop(edited, !looped);
                               }
                               else if (id == DUPLICATE)
                                   ConductorEditor::duplicate(edited, card);
                               else if (id == REMOVE)
                                   ConductorEditor::remove(edited, card);
                           });
                       });
}

void ConductorStrip::part_menu(int card, std::size_t instrument)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().hand_pans.size())
        return;
    const handpan::PlacedHandPan& pan = session->setup().hand_pans[instrument];
    const int current = session->setup().conductor.sections[static_cast<std::size_t>(card)].part_of(instrument);
    juce::PopupMenu menu;
    menu.addItem(REST, "Rest", true, current < 0);
    for (std::size_t p = 0; p < pan.parts.size(); ++p)
        menu.addItem(PART + static_cast<int>(p), juce::String(pan.parts[p].name), true, current == static_cast<int>(p));
    menu.addSeparator();
    if (current >= 0)
        menu.addItem(EDIT_PART, "Compose this part");
    menu.addItem(NEW_PART, "New part");
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(cards_[static_cast<std::size_t>(card)].get()),
        [this, card, instrument, current](int id) {
            StudioSession* now = audio_.session();
            if (id == 0 || now == nullptr || instrument >= now->setup().hand_pans.size())
                return;
            if (id == EDIT_PART)
            {
                if (on_compose)
                    on_compose(instrument, current);
                return;
            }
            int chosen = id == REST ? Section::NO_PART : id - PART;
            if (id == NEW_PART)
            {
                std::vector<handpan::HandPanPart> parts = now->setup().hand_pans[instrument].parts;
                const Section& section = now->setup().conductor.sections[static_cast<std::size_t>(card)];
                handpan::HandPanPart part;
                part.name = "Part " + std::to_string(parts.size() + 1);
                part.pattern = handpan::PatternEditor::blank(section.signature, 1);
                parts.push_back(part);
                chosen = static_cast<int>(parts.size()) - 1;
                now->set_parts(instrument, parts);
            }
            edit([&](Conductor& c) { ConductorEditor::set_part(c, card, instrument, chosen); });
            if (id == NEW_PART && on_compose)
                on_compose(instrument, chosen);
        });
}
} // namespace grms::ui
