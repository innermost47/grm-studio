// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The delays of a room's network (constants/room_tail.hpp), on the solver thread. Each line stands for a free path:
// distinct primes spread geometrically over LINE_SPAN, averaging the mean free path. Each line's decay all-pass brings
// the network's order to 0.15 T60 fs at the frequency that reverberates longest [SL61], and never below [D97]'s
// smallest share of its line; its delay is a distinct prime too, none a line's. Ported from GRM Monolith
// (RoomGeometry, RoomDecayDiffusion), the room's mean free path taken from its three free dimensions.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/room_tail.hpp"
#include "kit/primes.hpp"
#include "models/air_conditions.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"

namespace grms
{
class TailDelays
{
public:
    using Lengths = std::array<int, room_tail::LINES>;

    // samples
    static Lengths lines(double mean_free_path, double sound_speed, double sample_rate)
    {
        std::array<double, room_tail::LINES> ratios{};
        double mean_ratio = 0.0;
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            ratios[i] = std::pow(room_tail::LINE_SPAN,
                                 static_cast<double>(i) / static_cast<double>(room_tail::LINES - 1));
            mean_ratio += ratios[i] / static_cast<double>(room_tail::LINES);
        }
        const double mean_length = mean_free_path / sound_speed * sample_rate;
        Lengths lengths{};
        int previous = 1;
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            const int target = static_cast<int>(std::lround(mean_length * ratios[i] / mean_ratio));
            lengths[i] = Primes::next(std::max(target, previous + 1));
            previous = lengths[i];
        }
        return lengths;
    }

    // the network's order (samples) for this longest reverberation time
    static double required_order(double longest_reverb_time, double sample_rate)
    {
        return room_tail::MODAL_DENSITY_SECONDS * longest_reverb_time * sample_rate;
    }

    // the longest reverberation time on the loss design's grid, the one the network is made to reach
    static double longest_reverb_time(const RoomAcoustics& acoustics)
    {
        double longest = 0.0;
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            longest = std::max(longest, acoustics.reverb_time(GraphicEqualizerDesign::frequency(k)));
        return longest;
    }

    static Lengths decays(const Lengths& lines, double required_order)
    {
        double line_order = 0.0;
        for (const int length : lines)
            line_order += length;
        const double ratio = std::max(room_tail::DECAY_DIFFUSER_MIN_RATIO, required_order / line_order - 1.0);
        Lengths lengths{};
        int previous = 0;
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            int length =
                Primes::next(std::max(static_cast<int>(std::ceil(ratio * lines[i])), previous + 1));
            while (std::ranges::find(lines, length) != lines.end())
                length = Primes::next(length + 1);
            lengths[i] = length;
            previous = length;
        }
        return lengths;
    }

    // what the network must hold to become the largest room at the least absorption (air left out: longer still)
    struct Capacities
    {
        int line = 0;
        Lengths decays{};
    };

    static Capacities capacities(double sample_rate, const AirConditions& air)
    {
        const Vector3& size = room_tail::LARGEST_ROOM;
        const double volume = size.x * size.y * size.z;
        const double surface = 2.0 * (size.x * size.y + size.x * size.z + size.y * size.z);
        const double c = SoundSpeed::of(air);
        const Lengths longest_lines = lines(4.0 * volume / surface, c, sample_rate);
        const double longest_time =
            24.0 * std::numbers::ln10 * volume / (c * surface * room_tail::LEAST_ABSORPTION);
        return {longest_lines.back(), decays(longest_lines, required_order(longest_time, sample_rate))};
    }
};
} // namespace grms
