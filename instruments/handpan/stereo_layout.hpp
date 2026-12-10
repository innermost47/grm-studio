// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where each field sits on the instrument, as the player sees it from above, and where it sounds between the two
// channels. The ding is in the middle; the other fields ring it, evenly spaced: the lowest straight in front of the
// player (struck with the right hand), then up the scale on the left, on the right, on the left... the highest at the
// back (the layout of a handpan as Anthony plays it, 26/11/2026). A field is heard from the side it sits on, in two
// channels; the room places each field in space from the same ring (instruments/handpan/shell_layout.hpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/handpan/sound.hpp"
#include "models/handpan/sound_model.hpp"

namespace grms::handpan
{
class StereoLayout
{
public:
    // the angle (radians) of the k-th field of the ring (0 the lowest), out of `ring` fields: 0 in front of the
    // player, positive on their right
    static double ring_angle(int k, int ring)
    {
        const double step = 2.0 * std::numbers::pi / ring;
        const int side = (k + 1) / 2;                   // 0, 1, 1, 2, 2, ...
        return (k % 2 == 1 ? -1.0 : 1.0) * side * step; // 0, left, right, left, right, ...
    }

    // where a field at `angle` sounds, from -1 (left) to +1 (right)
    static double position(double angle) { return std::sin(angle); }

    // the channels' gains for a position and a stereo width (0 mono, 1 a field on the side hard in one channel), at
    // constant power, the middle at 1 in each channel (as loud in each as the mono render)
    static void gains(double position, double width, double& left, double& right)
    {
        const double phi = (std::clamp(width, 0.0, 1.0) * position + 1.0) * std::numbers::pi / 4.0;
        left = std::sqrt(2.0) * std::cos(phi);
        right = std::sqrt(2.0) * std::sin(phi);
    }

    // the angle of each field of these notes on the ring (the ding first, at 0 in the middle; the others in any
    // order): up the scale, as ring_angle() lays them
    static std::vector<double> angles(const std::vector<int>& notes)
    {
        std::vector<double> result(notes.size(), 0.0);
        std::vector<std::size_t> ring;
        for (std::size_t i = 1; i < notes.size(); ++i)
            ring.push_back(i);
        std::sort(ring.begin(), ring.end(), [&](std::size_t a, std::size_t b) { return notes[a] < notes[b]; });
        for (std::size_t k = 0; k < ring.size(); ++k)
            result[ring[k]] = ring_angle(static_cast<int>(k), static_cast<int>(ring.size()));
        return result;
    }

    // the position of each field of these notes (the ding first, the others in any order)
    static std::vector<double> positions(const std::vector<int>& notes)
    {
        std::vector<double> result = angles(notes);
        for (double& at : result)
            at = position(at);
        return result;
    }

    // the fields' positions and gains of a sound model, for these notes and this width: a change of width solves no
    // network
    static void apply(SoundModel& sound, const std::vector<int>& notes, double width)
    {
        const std::vector<double> at = positions(notes);
        for (std::size_t i = 0; i < notes.size() && i < sound.fields.size(); ++i)
        {
            sound.fields[i].position = at[i];
            gains(at[i], width, sound.fields[i].left_gain, sound.fields[i].right_gain);
        }
    }
};
} // namespace grms::handpan
