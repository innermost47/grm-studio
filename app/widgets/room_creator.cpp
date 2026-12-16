// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/room_creator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

#include "app/room/material_tint.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/button_width.hpp"
#include "app/widgets/room_text.hpp"
#include "app/widgets/choice_steps.hpp"
#include "constants/room_materials.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_creator.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "models/room_finish.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/room_finishes.hpp"
#include "session/room/room_editor.hpp"

namespace grms::ui
{
namespace
{
constexpr std::array<const char*, 3> AXES{"Length", "Width", "Height"};
constexpr std::array<const char*, rooms::FACES> FACES{"Back wall", "Front wall", "Right wall", "Left wall", "Floor",
                                                       "Ceiling"};
constexpr std::array<RoomFinish, 3> FINISHES{RoomFinish::live, RoomFinish::studio, RoomFinish::dead};
constexpr std::array<const char*, 3> FINISH_NAMES{"Live", "Studio", "Dead"};

// the materials from the one that sends the most back to the one that keeps the most: a step is a little more or
// less absorbing
const std::vector<SurfaceMaterialId>& by_absorption()
{
    static const std::vector<SurfaceMaterialId> order = [] {
        std::vector<SurfaceMaterialId> materials(rooms::MATERIAL_COUNT);
        for (std::size_t m = 0; m < materials.size(); ++m)
            materials[m] = static_cast<SurfaceMaterialId>(m);
        std::ranges::stable_sort(materials, [](SurfaceMaterialId a, SurfaceMaterialId b) {
            return MaterialTint::absorbs(a) < MaterialTint::absorbs(b);
        });
        return materials;
    }();
    return order;
}

// a length stepped: by the step of its size (finer in a small place)
double stepped_length(double length, int step)
{
    std::size_t band = 0;
    while (band + 1 < room_creator::STEPS.size() && length >= room_creator::STEP_LIMITS[band] - 1e-9)
        ++band;
    const double size = room_creator::STEPS[band];
    return std::round((length + step * size) / size) * size;
}

double& axis_of(Vector3& v, std::size_t axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }
} // namespace

RoomCreator::RoomCreator(StudioAudio& audio)
    : audio_(audio), view_(audio), name_(Typefaces::get().strong(typography::HEADING), "The room's name"),
      measures_{ChoiceStepper("The room's length: the arrows or the wheel"),
                ChoiceStepper("The room's width: the arrows or the wheel"),
                ChoiceStepper("The room's height: the arrows or the wheel")},
      finish_("Every face finished alike: live, as a studio, or dead"),
      faces_{ChoiceStepper("The back wall's material"), ChoiceStepper("The front wall's material"),
             ChoiceStepper("The right wall's material"), ChoiceStepper("The left wall's material"),
             ChoiceStepper("The floor's material"), ChoiceStepper("The ceiling's material")},
      done_("Compose in this room")
{
    addAndMakeVisible(view_);
    addAndMakeVisible(name_);
    view_.on_face = [this](RoomFace face) { pick(face); };
    name_.onTextChange = [this] {
        if (StudioSession* session = audio_.session())
            session->rename_room(name_.getText().trim().toStdString());
        changed();
    };
    for (std::size_t axis = 0; axis < measures_.size(); ++axis)
    {
        measures_[axis].set_text_height(typography::BODY);
        measures_[axis].set_justification(juce::Justification::centredRight);
        measures_[axis].on_step = [this, axis](int step) {
            StudioSession* session = audio_.session();
            if (session == nullptr)
                return;
            Vector3 size = session->setup().project.room.size;
            axis_of(size, axis) = stepped_length(axis_of(size, axis), step);
            session->resize_room(size);
            changed();
        };
        addAndMakeVisible(measures_[axis]);
    }
    finish_.set_text_height(typography::BODY);
    finish_.set_justification(juce::Justification::centredRight);
    finish_.on_step = [this](int step) {
        StudioSession* session = audio_.session();
        if (session == nullptr)
            return;
        const ShoeboxRoom& room = session->setup().project.room;
        std::size_t at = 1; // a finish of its own: from the studio's
        for (std::size_t f = 0; f < FINISHES.size(); ++f)
            if (RoomFinishes::finished(room.size, FINISHES[f]).faces == room.faces)
                at = f;
        session->finish_room(FINISHES[ChoiceSteps::stepped(FINISHES.size(), at, step)]);
        changed();
    };
    addAndMakeVisible(finish_);
    for (std::size_t f = 0; f < faces_.size(); ++f)
    {
        faces_[f].set_text_height(typography::BODY);
        faces_[f].set_justification(juce::Justification::centredRight);
        faces_[f].on_step = [this, f](int step) {
            StudioSession* session = audio_.session();
            if (session == nullptr)
                return;
            const std::vector<SurfaceMaterialId>& order = by_absorption();
            const SurfaceMaterialId now = session->setup().project.room.faces[f];
            const auto at = static_cast<std::size_t>(std::ranges::find(order, now) - order.begin());
            session->set_room_face(static_cast<RoomFace>(f), order[ChoiceSteps::stepped(order.size(), at, step)]);
            pick(static_cast<RoomFace>(f));
            changed();
        };
        addAndMakeVisible(faces_[f]);
    }
    done_.setToggleState(true, juce::dontSendNotification); // the look and feel draws it in the accent
    done_.onClick = [this] {
        if (on_done)
            on_done();
    };
    addAndMakeVisible(done_);
    refresh();
}

void RoomCreator::refresh()
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    const StudioProject& project = session->setup().project;
    name_.setText(juce::String(project.room_name), juce::dontSendNotification);
    Vector3 size = project.room.size;
    for (std::size_t axis = 0; axis < measures_.size(); ++axis)
        measures_[axis].show(RoomText::metres(axis_of(size, axis)));
    juce::String finish = "Own";
    for (std::size_t f = 0; f < FINISHES.size(); ++f)
        if (RoomFinishes::finished(project.room.size, FINISHES[f]).faces == project.room.faces)
            finish = FINISH_NAMES[f];
    finish_.show(finish, finish == "Own");
    for (std::size_t f = 0; f < faces_.size(); ++f)
        faces_[f].show(juce::String(std::string(RoomAbsorption::material(project.room.faces[f]).name)));
    Composition built;
    built.room = project.room;
    built.room_name = project.room_name;
    place_ = RoomEditor::preset_of(built);
    view_.refresh();
    repaint();
}

void RoomCreator::changed()
{
    refresh();
    if (on_changed)
        on_changed();
}

void RoomCreator::pick(std::optional<RoomFace> face)
{
    picked_ = face;
    view_.set_picked(face);
    repaint();
}

juce::Rectangle<float> RoomCreator::place_area(std::size_t place) const
{
    return places_.toFloat()
        .withTrimmedTop(static_cast<float>(room_creator::HEADING))
        .withY(static_cast<float>(places_.getY() + room_creator::HEADING) +
               static_cast<float>(place * room_creator::PLACE_ROW))
        .withHeight(static_cast<float>(room_creator::PLACE_ROW));
}

juce::Rectangle<int> RoomCreator::row_of(juce::Rectangle<int> area, std::size_t row)
{
    return area.withY(area.getY() + static_cast<int>(row) * room_creator::ROW).withHeight(room_creator::ROW);
}

juce::Rectangle<int> RoomCreator::measure_row(std::size_t row) const { return row_of(measures_area_, row); }

juce::Rectangle<int> RoomCreator::face_row(std::size_t face) const
{
    return row_of(faces_area_.withTrimmedTop(room_creator::HEADING), face);
}

void RoomCreator::click(juce::Point<float> at)
{
    for (std::size_t p = 0; p < places::PRESETS.size(); ++p)
        if (place_area(p).contains(at))
        {
            if (StudioSession* session = audio_.session())
                session->start_from(places::PRESETS[p]);
            pick(std::nullopt);
            changed();
            return;
        }
    for (std::size_t f = 0; f < faces_.size(); ++f)
        if (face_row(f).withRight(faces_[f].getX()).toFloat().contains(at))
            pick(static_cast<RoomFace>(f));
}

void RoomCreator::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mouseWasDraggedSinceMouseDown())
        click(e.position);
}

void RoomCreator::resized()
{
    auto area = getLocalBounds();
    column_ = area.removeFromRight(room_creator::COLUMN);
    area.removeFromRight(spacing::XL);
    view_.setBounds(area);

    auto column = column_;
    auto bottom = column.removeFromBottom(dimensions::BUTTON_HEIGHT);
    done_.setBounds(bottom.removeFromRight(std::max(room_creator::DONE, ButtonWidth::of(done_))));
    readout_ = bottom;
    column.removeFromBottom(spacing::LG);
    places_ = column.removeFromTop(room_creator::HEADING +
                                   static_cast<int>(places::PRESETS.size()) * room_creator::PLACE_ROW);
    column.removeFromTop(spacing::LG);
    name_.setBounds(column.removeFromTop(room_creator::HEADING + spacing::SM).withTrimmedLeft(-spacing::XS));
    measures_area_ = column.removeFromTop(static_cast<int>(measures_.size() + 1) * room_creator::ROW);
    for (std::size_t axis = 0; axis < measures_.size(); ++axis)
        measures_[axis].setBounds(measure_row(axis).withTrimmedLeft(room_creator::LABEL));
    finish_.setBounds(measure_row(measures_.size()).withTrimmedLeft(room_creator::LABEL));
    column.removeFromTop(spacing::LG);
    faces_area_ = column.removeFromTop(room_creator::HEADING + static_cast<int>(faces_.size()) * room_creator::ROW);
    for (std::size_t f = 0; f < faces_.size(); ++f)
        faces_[f].setBounds(face_row(f).withTrimmedLeft(room_creator::LABEL + room_creator::SWATCH + spacing::SM));
}

void RoomCreator::paint(juce::Graphics& g)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    const StudioProject& project = session->setup().project;
    const auto heading = [&](juce::Rectangle<int> at, const juce::String& text) {
        g.setFont(Typefaces::get().heading(typography::SMALL));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(text, at.withHeight(room_creator::HEADING), juce::Justification::centredLeft, false);
    };
    const auto label = [&](juce::Rectangle<int> row, const juce::String& text, bool lit) {
        g.setFont(Typefaces::get().body(typography::BODY));
        g.setColour(juce::Colour(lit ? colours::ACCENT : colours::TEXT));
        g.drawText(text, row.withWidth(room_creator::LABEL), juce::Justification::centredLeft, false);
    };

    // the places offered, the one the room is tinted
    heading(places_, "START FROM");
    for (std::size_t p = 0; p < places::PRESETS.size(); ++p)
    {
        const juce::Rectangle<float> row = place_area(p);
        if (place_ == p)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(opacity::PRESSED));
            g.fillRoundedRectangle(row.reduced(0.0f, 2.0f), borders::CORNER);
        }
        const PlacePreset& place = places::PRESETS[p];
        auto text = row.reduced(static_cast<float>(spacing::MD), static_cast<float>(spacing::XS));
        g.setFont(Typefaces::get().strong(typography::BODY));
        g.setColour(juce::Colour(place_ == p ? colours::ACCENT : colours::TEXT));
        g.drawText(juce::String(std::string(place.name)), text.removeFromTop(text.getHeight() / 2.0f),
                   juce::Justification::centredLeft, false);
        g.drawText(RoomText::size(place.size), text.withTop(row.getY()).withBottom(text.getY()),
                   juce::Justification::centredRight, false);
        g.setFont(Typefaces::get().body(typography::SMALL));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(juce::String(std::string(place.purpose)), text, juce::Justification::centredLeft, false);
    }

    // its measures and finish
    for (std::size_t axis = 0; axis < measures_.size(); ++axis)
        label(measure_row(axis), AXES[axis], false);
    label(measure_row(measures_.size()), "Finish", false);

    // each face, the colour of what it absorbs; the bar from what reflects to what absorbs
    heading(faces_area_, "FACES");
    for (std::size_t f = 0; f < faces_.size(); ++f)
    {
        auto row = face_row(f);
        const bool lit = picked_ && static_cast<std::size_t>(*picked_) == f;
        const auto swatch = row.removeFromLeft(room_creator::SWATCH).withSizeKeepingCentre(room_creator::SWATCH,
                                                                                           room_creator::SWATCH);
        g.setColour(juce::Colour(MaterialTint::of(project.room.faces[f])));
        g.fillRoundedRectangle(swatch.toFloat(), borders::CORNER / 2.0f);
        row.removeFromLeft(spacing::SM);
        label(row, FACES[f], lit);
    }
    // on the heading's row, at its right: reflects [the bar] absorbs
    const juce::Font caption = Typefaces::get().body(typography::CAPTION);
    const auto width_of = [&caption](const juce::String& text) {
        return static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(caption, text)));
    };
    auto legend = faces_area_.withHeight(room_creator::HEADING);
    g.setFont(caption);
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.drawText("absorbs", legend.removeFromRight(width_of("absorbs")), juce::Justification::centredRight, false);
    legend.removeFromRight(spacing::SM);
    const auto bar = legend.removeFromRight(room_creator::LEGEND_WIDTH)
                         .withSizeKeepingCentre(room_creator::LEGEND_WIDTH, room_creator::LEGEND);
    legend.removeFromRight(spacing::SM);
    g.drawText("reflects", legend.removeFromRight(width_of("reflects")), juce::Justification::centredRight, false);
    for (int x = 0; x < bar.getWidth(); ++x)
    {
        g.setColour(juce::Colour(MaterialTint::along(static_cast<double>(x) / std::max(1, bar.getWidth() - 1))));
        g.fillRect(bar.getX() + x, bar.getY(), 1, bar.getHeight());
    }

    // what the room makes of the sound
    const RoomAcoustics acoustics(project.room, project.air);
    const juce::String dot = juce::String::fromUTF8("  \xc2\xb7  ");
    g.setFont(Typefaces::get().body(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT));
    g.drawText(RoomText::volume(acoustics.volume()) + dot + RoomText::reverb(acoustics.told_reverb_time()), readout_,
               juce::Justification::centredLeft, false);
}
} // namespace grms::ui
