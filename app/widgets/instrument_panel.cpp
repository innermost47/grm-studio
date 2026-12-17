// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/instrument_panel.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <string>
#include <variant>

#include "app/style/typefaces.hpp"
#include "constants/angles.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/typography.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "kit/note_names.hpp"

namespace grms::ui
{
namespace
{
juce::String metres(double value) { return juce::String(value, 2) + " m"; }

juce::String degrees(double value)
{
    return juce::String(static_cast<int>(std::lround(std::remainder(value, 360.0)))) + juce::String::fromUTF8("\xc2\xb0");
}

// the hand pan picked, if the session has it
const PlacedInstrument* picked_of(StudioAudio& audio, std::size_t instrument)
{
    const StudioSession* session = audio.session();
    if (session == nullptr || session->hand_pan_body(instrument) == nullptr)
        return nullptr;
    return &session->setup().project.instruments[instrument];
}

// what the hand pan `pan` was chosen to be
const handpan::Settings& settings_of(const PlacedInstrument& pan)
{
    return std::get<handpan::HandPanBody>(pan.body).settings;
}
} // namespace

InstrumentPanel::InstrumentPanel(StudioAudio& audio)
    : audio_(audio), scale_("Scale: scroll, or click either side"),
      height_("Height on its stand: scroll, or click either side"), ears_db_(meter::FLOOR_DB),
      frames_(this, [this](double seconds) { advance(seconds); })
{
    for (ChoiceStepper* stepper : {&scale_, &height_})
    {
        stepper->set_justification(juce::Justification::centredRight);
        stepper->set_text_height(typography::BODY);
    }
    scale_.on_step = [this](int step) { step_scale(step); };
    height_.on_step = [this](int step) { step_height(step); };
    addAndMakeVisible(scale_);
    addAndMakeVisible(height_);
    addAndMakeVisible(meter_);
}

void InstrumentPanel::pick(std::size_t instrument)
{
    instrument_ = instrument;
    refresh();
}

void InstrumentPanel::advance(double seconds)
{
    const auto elapsed = static_cast<float>(last_frame_ > 0.0 ? seconds - last_frame_ : 0.0);
    last_frame_ = seconds;
    const std::array<float, 2> peaks = audio_.ear_peaks();
    meter_.feed(peaks, seconds);
    const float peak = std::max(peaks[0], peaks[1]);
    const float db = peak > 0.0f ? 20.0f * std::log10(peak) : meter::FLOOR_DB;
    ears_db_ = std::max({db, ears_db_ - meter::FALL_DB_PER_SECOND * elapsed, meter::FLOOR_DB});
    repaint(level_);
}

void InstrumentPanel::refresh()
{
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    const std::size_t fields = pan != nullptr ? settings_of(*pan).notes.size() : 0;
    while (notes_.size() > fields)
        notes_.pop_back();
    while (notes_.size() < fields)
    {
        const std::size_t field = notes_.size();
        auto note = std::make_unique<ChoiceStepper>(field == 0 ? "The ding's note: scroll, or click either side"
                                                               : "This field's note: scroll, or click either side");
        note->set_justification(field == 0 ? juce::Justification::centredRight : juce::Justification::centredLeft);
        note->set_text_height(typography::BODY);
        note->on_step = [this, field](int step) { step_note(field, step); };
        addAndMakeVisible(*note);
        notes_.push_back(std::move(note));
    }
    scale_.setVisible(pan != nullptr);
    height_.setVisible(pan != nullptr);
    if (pan != nullptr)
    {
        const std::string found = handpan::ScaleFinder::name(settings_of(*pan).notes);
        scale_.show(found.empty() ? juce::String("custom") : juce::String(found), found.empty());
        for (std::size_t f = 0; f < fields; ++f)
            notes_[f]->show(juce::String::fromUTF8(notes::name_of_midi(settings_of(*pan).notes[f]).c_str()));
        height_.show(metres(pan->pose.position.z) + (settings_of(*pan).on_lap ? " on the lap" : " on a stand"),
                     settings_of(*pan).on_lap);
    }
    resized();
    repaint();
}

void InstrumentPanel::step_scale(int step)
{
    StudioSession* session = audio_.session();
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr)
        return;
    const std::optional<std::vector<int>> notes = handpan::ScaleFinder::stepped(settings_of(*pan).notes, step);
    if (!notes)
        return;
    session->set_notes(instrument_, *notes);
    if (on_changed)
        on_changed();
}

void InstrumentPanel::step_note(std::size_t field, int step)
{
    StudioSession* session = audio_.session();
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr || field >= settings_of(*pan).notes.size())
        return;
    std::vector<int> notes = settings_of(*pan).notes;
    const int tuned = std::clamp(notes[field] + step, handpan::NOTE_LOWEST, handpan::NOTE_HIGHEST);
    if (tuned == notes[field])
        return;
    notes[field] = tuned;
    session->set_notes(instrument_, notes);
    if (on_changed)
        on_changed();
}

void InstrumentPanel::step_height(int step)
{
    StudioSession* session = audio_.session();
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr)
        return;
    const double height = std::round(pan->pose.position.z / stand::HEIGHT_STEP + step) * stand::HEIGHT_STEP;
    if (session->set_height(instrument_, height) && on_changed)
        on_changed();
}

void InstrumentPanel::resized()
{
    auto area = getLocalBounds().reduced(spacing::XXL, spacing::XL);
    auto bottom = area.removeFromBottom(std::min(area.getHeight() / 3, dimensions::LEVEL_AREA));
    bottom.removeFromTop(static_cast<int>(typography::SMALL) + spacing::MD);
    meter_.setBounds(bottom.removeFromLeft(PeakMeter::preferred_width()));
    bottom.removeFromLeft(spacing::LG);
    level_ = bottom;

    // under the name and what it is: the scale, the ding, the fields in a grid, the height; each row's name drawn
    area.removeFromTop(static_cast<int>(typography::SMALL + typography::BODY) + spacing::LG + spacing::MD);
    // a stepper's text on the edges the other values keep, its arrows (shown under the mouse) in the margin
    const int arrow = conductor::STEPPER_ARROW;
    const auto value_of = [&area] {
        const auto row = area.removeFromTop(stand::VALUE_ROW);
        return row.withLeft(row.getCentreX()).withRight(row.getRight() + conductor::STEPPER_ARROW);
    };
    scale_.setBounds(value_of());
    if (!notes_.empty())
        notes_[0]->setBounds(value_of());
    const int cell = area.getWidth() / stand::NOTE_COLUMNS;
    for (std::size_t f = 1; f < notes_.size(); ++f)
    {
        const auto column = static_cast<int>((f - 1) % stand::NOTE_COLUMNS);
        if (column == 0)
            area.removeFromTop(stand::VALUE_ROW);
        notes_[f]->setBounds(area.getX() + column * cell - arrow, area.getY() - stand::VALUE_ROW, cell,
                             stand::VALUE_ROW);
    }
    height_.setBounds(value_of());
    place_top_ = area.getY() + spacing::LG;
}

float InstrumentPanel::paint_section(juce::Graphics& g, const juce::String& heading,
                                     const std::vector<std::pair<juce::String, juce::String>>& rows,
                                     float top) const
{
    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL, spacing::XL);
    float y = top;
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(heading, juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::MD;
    g.setFont(Typefaces::get().body(typography::BODY));
    for (const auto& [name, value] : rows)
    {
        const juce::Rectangle<float> row(area.getX(), y, area.getWidth(), static_cast<float>(stand::VALUE_ROW));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(name, row, juce::Justification::centredLeft);
        g.setColour(juce::Colour(colours::TEXT));
        g.drawText(value, row, juce::Justification::centredRight);
        y += row.getHeight();
    }
    return y - top + spacing::LG;
}

void InstrumentPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE));
    g.drawVerticalLine(0, 0.0f, static_cast<float>(getHeight()));
    g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
    StudioSession* session = audio_.session();
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr)
        return;

    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL, spacing::XL);
    float y = area.getY();
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(juce::String(pan->name).toUpperCase(),
               juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::SM;
    const std::size_t fields = settings_of(*pan).notes.size();
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(juce::String::fromUTF8("steel \xc2\xb7 ") + juce::String(static_cast<int>(fields)) +
                   juce::String::fromUTF8(" fields \xc2\xb7 ") +
                   juce::String(static_cast<int>(StudioSession::points_of(pan->body))) + " points" +
                   (session->loaded(instrument_) ? juce::String() : juce::String::fromUTF8(" \xc2\xb7 not played")),
               juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::BODY + spacing::SM),
               juce::Justification::centredLeft);

    // each control's name, on its left
    g.setColour(juce::Colour(colours::TEXT_DIM));
    for (const auto& [name, control] : std::initializer_list<std::pair<const char*, const juce::Component*>>{
             {"scale", &scale_}, {"ding", notes_.empty() ? nullptr : notes_[0].get()}, {"height", &height_}})
        if (control != nullptr)
        {
            const auto left = static_cast<int>(area.getX());
            g.drawText(name, control->getBounds().withX(left).withWidth(control->getX() - left),
                       juce::Justification::centredLeft);
        }

    // where it stands, seen from the listener: ahead of them, to their left, how far, which way it faces
    const Pose& listener = session->setup().project.listener;
    const double dx = pan->pose.position.x - listener.position.x, dy = pan->pose.position.y - listener.position.y;
    const double yaw = listener.yaw * angles::RADIANS_PER_DEGREE;
    const double ahead = std::cos(yaw) * dx + std::sin(yaw) * dy, left = -std::sin(yaw) * dx + std::cos(yaw) * dy;
    paint_section(g, "PLACE",
                  {{"ahead of you", metres(ahead)},
                   {left >= 0.0 ? "to your left" : "to your right", metres(std::fabs(left))},
                   {"distance", metres(std::hypot(dx, dy))},
                   {"facing", degrees(pan->pose.yaw)}},
                  static_cast<float>(place_top_));

    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    const int heading = static_cast<int>(typography::SMALL) + spacing::MD;
    g.drawText("LEVEL", juce::Rectangle<int>(static_cast<int>(area.getX()), meter_.getY() - heading, level_.getRight(),
                                             heading - spacing::XS),
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(juce::String(ears_db_, 1) + " dBFS at the ears", level_, juce::Justification::centredLeft);
}
} // namespace grms::ui
