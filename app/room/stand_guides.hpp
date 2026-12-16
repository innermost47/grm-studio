// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a stand's gesture shows in the room while it lasts (Anthony, 16/12/2026: a 3D guide when a stand is moved,
// turned or raised, as 3D studios draw theirs), drawn through the room's camera (app/room/room_camera.hpp) round the
// instrument grabbed, a plumb line down to its shadow (app/room/floor_shadow.hpp): moved, the room's x and y axes
// through it across the room, the footprint it left and the way since, how far along each axis; turned, the ring of
// the vertical axis round its player, the part swept filled, by how much; raised, a rule of the vertical axis from the
// floor beside it, the heights a human plays it at tinted along it, the elbow marked, its height told. Footprints,
// axes and ring lie on the level plane of its rim, as its rings, so that they stay with it.
#pragma once

#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/room/room_camera.hpp"
#include "models/height_range.hpp"
#include "models/pose.hpp"

namespace grms::ui
{
class StandGuides
{
public:
    // what a painter draws: the lines, among the instruments (the domes hide what is behind them), or the text, over
    // everything
    enum class Layer
    {
        lines,
        text,
    };

    // an instrument `radius` (m) from its axis to its edge, moved with its stand from `from` to `to`, in a room of
    // `room` (m)
    static void paint_move(juce::Graphics& g, const RoomCamera& camera, const Pose& from, const Pose& to,
                           double radius, const Vector3& room, Layer layer);
    // an instrument `radius` from its axis to its edge, at `from` when its player, standing at `player`, began
    // turning, gone round them by `turn` degrees (to the left), now at `to`
    static void paint_turn(juce::Graphics& g, const RoomCamera& camera, const Pose& player, const Pose& from,
                           const Pose& to, double turn, double radius, Layer layer);
    // an instrument posed at `pose`, `radius` (m) from its axis to its edge, which may stand within `heights`; at
    // `at_elbow` its player's hands play it at their elbow. The rule stands beside it, as the eyes see it, every
    // height told as its pose's (as the panels tell it)
    static void paint_height(juce::Graphics& g, const RoomCamera& camera, const Pose& pose, double radius,
                             const HeightRange& heights, double at_elbow, Layer layer);

private:
    // the level circle of `radius` round `centre`, from `from_yaw` through `turn` degrees
    static juce::Path level_arc(const RoomCamera& camera, const Vector3& centre, double radius, double from_yaw,
                                double turn);
    // a level circle of `radius` round `centre`, dashed when it is where the gesture began
    static void footprint(juce::Graphics& g, const RoomCamera& camera, const Vector3& centre, double radius,
                          bool start);
    // the line from `at` straight down to the floor, where its shadow falls
    static void plumb(juce::Graphics& g, const RoomCamera& camera, const Vector3& at);
    // `text` written right of `at` (or left of it), its middle level with it
    static void label(juce::Graphics& g, juce::Point<float> at, const juce::String& text, juce::Colour colour,
                      bool left);
    // the colour of what the gesture began from, or of where it is
    static juce::Colour colour(bool start);
};
} // namespace grms::ui
