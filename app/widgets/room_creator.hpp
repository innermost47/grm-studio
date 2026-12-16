// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Step one of a project (Anthony, 16/12/2026): the room built before anything is placed in it or composed, as the
// cathedral builders built for the sound. On the left the place seen from outside (app/widgets/place_view.hpp); on
// the right what builds it: the places offered (constants/places.hpp, the first chosen for those who want to compose
// at once), its name, its length, width and height, its finish, each face's material in the colour of what it absorbs,
// its volume and reverberation time. Each change is heard at once and is a step of the history; a face clicked in the
// view is the one its row changes. Room is kept below the faces for what will furnish the place (ticket 25).
#pragma once

#include <array>
#include <functional>
#include <optional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/name_label.hpp"
#include "app/widgets/place_view.hpp"
#include "constants/places.hpp"
#include "constants/rooms.hpp"
#include "models/room_face.hpp"

namespace grms::ui
{
class RoomCreator : public juce::Component
{
public:
    explicit RoomCreator(StudioAudio& audio);

    // the room built: compose in it
    std::function<void()> on_done;
    // the room changed (what shows it elsewhere refreshed)
    std::function<void()> on_changed;

    // read again from the session
    void refresh();

    // what it shows, for the tests
    PlaceView& view() { return view_; }
    ChoiceStepper& measure(std::size_t axis) { return measures_[axis]; }
    ChoiceStepper& finish() { return finish_; }
    ChoiceStepper& face(RoomFace face) { return faces_[static_cast<std::size_t>(face)]; }
    juce::Point<float> place_point(std::size_t place) const { return place_area(place).getCentre(); }
    juce::TextButton& done() { return done_; }
    std::optional<RoomFace> picked() const { return picked_; }
    void click(juce::Point<float> at);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> place_area(std::size_t place) const;
    // row `row` of an area, a row of the measures (the finish after them), a face's row below its heading
    static juce::Rectangle<int> row_of(juce::Rectangle<int> area, std::size_t row);
    juce::Rectangle<int> measure_row(std::size_t row) const;
    juce::Rectangle<int> face_row(std::size_t face) const;
    void changed();
    void pick(std::optional<RoomFace> face);

    StudioAudio& audio_;
    PlaceView view_;
    NameLabel name_;
    std::array<ChoiceStepper, 3> measures_;
    ChoiceStepper finish_;
    std::array<ChoiceStepper, rooms::FACES> faces_;
    juce::TextButton done_;
    std::optional<RoomFace> picked_;
    std::optional<std::size_t> place_; // the place offered the room is
    juce::Rectangle<int> column_, places_, measures_area_, faces_area_, readout_;
};
} // namespace grms::ui
