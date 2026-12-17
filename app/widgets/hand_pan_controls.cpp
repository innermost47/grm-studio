// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/hand_pan_controls.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <variant>

#include "constants/handpan/scales.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/typography.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "kit/note_names.hpp"

namespace grms::ui
{
namespace
{
// the hand pan `instrument` of the session, if it is one
const handpan::HandPanBody* pan_of(StudioAudio& audio, std::size_t instrument)
{
    const StudioSession* session = audio.session();
    return session != nullptr ? session->hand_pan_body(instrument) : nullptr;
}
} // namespace

HandPanControls::HandPanControls(StudioAudio& audio)
    : InstrumentControls(audio), scale_("Scale: scroll, or click either side"),
      height_("Height on its stand: scroll, or click either side")
{
    scale_.on_step = [this](int step) { step_scale(step); };
    height_.on_step = [this](int step) { step_height(step); };
    add_stepper(scale_);
    add_stepper(height_);
}

void HandPanControls::show(std::size_t instrument)
{
    instrument_ = instrument;
    const handpan::HandPanBody* pan = pan_of(audio_, instrument_);
    const std::size_t fields = pan != nullptr ? pan->settings.notes.size() : 0;
    while (notes_.size() > fields)
        notes_.pop_back();
    while (notes_.size() < fields)
    {
        const std::size_t field = notes_.size();
        auto note = std::make_unique<ChoiceStepper>(field == 0 ? "The ding's note: scroll, or click either side"
                                                               : "This field's note: scroll, or click either side");
        add_stepper(*note);
        if (field != 0)
            note->set_justification(juce::Justification::centredLeft);
        note->on_step = [this, field](int step) { step_note(field, step); };
        notes_.push_back(std::move(note));
    }
    if (pan != nullptr)
    {
        const std::string found = handpan::ScaleFinder::name(pan->settings.notes);
        scale_.show(found.empty() ? juce::String("custom") : juce::String(found), found.empty());
        for (std::size_t f = 0; f < fields; ++f)
            notes_[f]->show(juce::String::fromUTF8(notes::name_of_midi(pan->settings.notes[f]).c_str()));
        const double z = audio_.session()->setup().project.instruments[instrument_].pose.position.z;
        height_.show(juce::String(z, 2) + " m" + (pan->settings.on_lap ? " on the lap" : " on a stand"),
                     pan->settings.on_lap);
    }
    resized();
    repaint();
}

juce::String HandPanControls::summary() const
{
    const handpan::HandPanBody* pan = pan_of(audio_, instrument_);
    return juce::String::fromUTF8("steel \xc2\xb7 ") +
           juce::String(static_cast<int>(pan != nullptr ? pan->settings.notes.size() : 0)) + " fields";
}

int HandPanControls::preferred_height() const
{
    // the scale, the ding, the other fields in their grid, the height
    const auto others = static_cast<int>(notes_.size() > 1 ? notes_.size() - 1 : 0);
    return (3 + (others + stand::NOTE_COLUMNS - 1) / stand::NOTE_COLUMNS) * stand::VALUE_ROW;
}

void HandPanControls::step_scale(int step)
{
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* pan = pan_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr)
        return;
    const std::optional<std::vector<int>> notes = handpan::ScaleFinder::stepped(pan->settings.notes, step);
    if (!notes)
        return;
    session->set_notes(instrument_, *notes);
    changed();
}

void HandPanControls::step_note(std::size_t field, int step)
{
    StudioSession* session = audio_.session();
    const handpan::HandPanBody* pan = pan_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr || field >= pan->settings.notes.size())
        return;
    std::vector<int> notes = pan->settings.notes;
    const int tuned = std::clamp(notes[field] + step, handpan::NOTE_LOWEST, handpan::NOTE_HIGHEST);
    if (tuned == notes[field])
        return;
    notes[field] = tuned;
    session->set_notes(instrument_, notes);
    changed();
}

void HandPanControls::step_height(int step)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || pan_of(audio_, instrument_) == nullptr)
        return;
    const double z = session->setup().project.instruments[instrument_].pose.position.z;
    const double height = std::round(z / stand::HEIGHT_STEP + step) * stand::HEIGHT_STEP;
    if (session->set_height(instrument_, height))
        changed();
}

void HandPanControls::resized()
{
    auto area = rows();
    scale_.setBounds(value_row(area));
    if (!notes_.empty())
        notes_[0]->setBounds(value_row(area));
    // the other fields in a grid, each text against its cell's left, its arrow in the margin before it
    const int arrow = conductor::STEPPER_ARROW;
    const int cell = area.getWidth() / stand::NOTE_COLUMNS;
    for (std::size_t f = 1; f < notes_.size(); ++f)
    {
        const auto column = static_cast<int>((f - 1) % stand::NOTE_COLUMNS);
        if (column == 0)
            area.removeFromTop(stand::VALUE_ROW);
        notes_[f]->setBounds(area.getX() + column * cell - arrow, area.getY() - stand::VALUE_ROW, cell,
                             stand::VALUE_ROW);
    }
    height_.setBounds(value_row(area));
}

void HandPanControls::paint(juce::Graphics& g)
{
    paint_names(g, {{"scale", &scale_}, {"ding", notes_.empty() ? nullptr : notes_[0].get()}, {"height", &height_}});
}
} // namespace grms::ui
