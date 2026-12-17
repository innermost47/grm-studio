// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's own shapes (models/feel/lane_shape.hpp), offered after the common ones
// (modules/feel/common_shapes.hpp) on its lanes (constants/didgeridoo/shapes.hpp):
//   Breath  Accents (a push on each beat, fading), Offbeat accents;
//   Vowel   Di-ri (the tongue's groove on the quarters of each beat), Wah (low to high and back each beat), Ka (a
//           flick of the tongue each half beat);
//   Toot    Bar end (a toot on each bar's last beat);
//   Voice   Syllables (a burst each quarter of a beat), Barks (one at each beat), Howl (swelling across the zone);
//   Pitch   Howl (up, held, falling away), Climb and fall, Barks (falling at each beat);
//   Nose    Bar end (a breath before each bar), Every other bar.
// Lips use the common shapes alone.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>

#include "constants/didgeridoo/shapes.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "models/feel/lane_shape.hpp"
#include "modules/feel/common_shapes.hpp"

namespace grms::didgeridoo
{
class DidgeridooShapes
{
public:
    using Context = feel::ShapeContext;

    static std::span<const feel::LaneShape> of(std::size_t lane)
    {
        static constexpr std::array<feel::LaneShape, 2> breath{{
            {"Accents", [](const Context& c) { return std::exp(-in_beat(c) / ACCENT_DECAY_BEATS); }},
            {"Offbeat accents",
             [](const Context& c) { return std::exp(-std::fmod(in_beat(c) + 0.5, 1.0) / ACCENT_DECAY_BEATS); }},
        }};
        static constexpr std::array<feel::LaneShape, 3> vowel{{
            {"Di-ri", groove},
            {"Wah", [](const Context& c) { return 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * in_beat(c)); }},
            {"Ka", [](const Context& c) { return 0.5 + 0.5 * std::cos(4.0 * std::numbers::pi * in_beat(c)); }},
        }};
        static constexpr std::array<feel::LaneShape, 1> toot{{
            {"Bar end",
             [](const Context& c) {
                 return c.in_bar >= c.beats_per_bar - 1 && in_beat(c) < PULSE_LENGTH ? 1.0 : 0.0;
             }},
        }};
        static constexpr std::array<feel::LaneShape, 3> voice{{
            {"Syllables",
             [](const Context& c) {
                 const double syllable = std::fmod(4.0 * in_beat(c), 1.0);
                 return std::pow(std::sin(std::numbers::pi * std::min(syllable / SYLLABLE_OPEN, 1.0)), 2.0);
             }},
            {"Barks",
             [](const Context& c) {
                 return in_beat(c) < BARK_BEATS ? std::sin(std::numbers::pi * in_beat(c) / BARK_BEATS) : 0.0;
             }},
            {"Howl", [](const Context& c) { return 0.6 + 0.4 * std::sin(std::numbers::pi * c.x); }},
        }};
        static constexpr std::array<feel::LaneShape, 3> pitch{{
            {"Howl", howl},
            {"Climb and fall",
             [](const Context& c) { return c.x < CACKLE_TOP ? c.x / CACKLE_TOP : (1.0 - c.x) / (1.0 - CACKLE_TOP); }},
            {"Barks",
             [](const Context& c) { return in_beat(c) < BARK_BEATS ? 1.0 - smooth(in_beat(c) / BARK_BEATS) : 0.0; }},
        }};
        static constexpr std::array<feel::LaneShape, 2> nose{{
            {"Bar end", [](const Context& c) { return c.in_bar >= c.beats_per_bar - INHALE_BEATS ? 1.0 : 0.0; }},
            {"Every other bar",
             [](const Context& c) {
                 return c.bar % 2 == 1 && c.in_bar >= c.beats_per_bar - INHALE_BEATS ? 1.0 : 0.0;
             }},
        }};
        switch (lane)
        {
        case DidgeridooLanes::breath:
            return breath;
        case DidgeridooLanes::vowel:
            return vowel;
        case DidgeridooLanes::toot:
            return toot;
        case DidgeridooLanes::voice:
            return voice;
        case DidgeridooLanes::pitch:
            return pitch;
        case DidgeridooLanes::nose:
            return nose;
        default:
            return {};
        }
    }

private:
    static constexpr double PULSE_LENGTH = feel::PULSE_LENGTH;

    static double in_beat(const Context& c) { return feel::CommonShapes::in_beat(c); }

    static double smooth(double x) { return x * x * (3.0 - 2.0 * x); }

    // the tongue on each quarter of the beat, gliding from the one before
    static double groove(const Context& c)
    {
        const double quarter = 4.0 * in_beat(c);
        const auto k = static_cast<std::size_t>(quarter) % GROOVE_TONGUE.size();
        const double from = GROOVE_TONGUE[(k + GROOVE_TONGUE.size() - 1) % GROOVE_TONGUE.size()], to = GROOVE_TONGUE[k];
        return from + (to - from) * std::min((quarter - std::floor(quarter)) / 4.0 / GLIDE_BEATS, 1.0);
    }

    static double howl(const Context& c)
    {
        if (c.x < HOWL_RISE)
            return smooth(c.x / HOWL_RISE);
        if (c.x < HOWL_HOLD)
            return 1.0;
        return 1.0 - (1.0 - HOWL_SETTLE) * smooth((c.x - HOWL_HOLD) / (1.0 - HOWL_HOLD));
    }
};
} // namespace grms::didgeridoo
