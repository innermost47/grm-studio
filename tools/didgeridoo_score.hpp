// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// grms::tools::DidgeridooScore: a performance for tools/render_didgeridoo.cpp, what the player does at each moment
// (models/didgeridoo/playing.hpp), in five parts over about thirty seconds:
//   0-5 s    the attack, a slow vowel, low-high-low;
//   5-13 s   a groove of the tongue on sixteenths, accents on the beats, a breath through the nose every two seconds
//            (the cheeks blowing for 0.2 s [T06], the low tongue sealing the mouth, an accent [W24]);
//   13-18 s  the groove with toots, the lips tightened onto the second resonance;
//   18-24 s  singing: a fifth above the drone [W24], then the octave, then a howl gliding up and back;
//   24-30 s  the groove again, a last toot, the breath let go.
// Every note is attacked as players attack it, the breath let through at once by the tongue (the loop, blown up
// slowly with the tongue high, settles instead on the second resonance with the lips barely moving: a regime no
// player keeps), and each toot is tongued in and out, the air stopped for an instant. The pressure wavers a little,
// as a player's does (slow sines, a choice). Everything else is the loop's.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "constants/didgeridoo/player.hpp"
#include "models/didgeridoo/playing.hpp"

namespace grms::tools
{
class DidgeridooScore
{
public:
    static constexpr double LENGTH = 30.0; // s

    // `lungs`: the pressure the calibrated player blows (Pa); `drone`: the drone it plays (Hz)
    DidgeridooScore(double lungs, double drone) : lungs_(lungs), drone_(drone) {}

    didgeridoo::Playing at(double t) const
    {
        didgeridoo::Playing p;
        p.tongue = tongue(t);
        p.tension = tension(t);
        p.voice = voice(t);
        p.cheeks = breathing(t);
        double pressure = breath(t) * (1.0 + accents(t) + waver(t));
        if (p.cheeks)
            pressure *= 1.0 + CHEEK_PUSH;
        if (p.tension > 1.0)
            pressure *= 1.0 + TOOT_PUSH * (p.tension - 1.0) / (TOOT_TENSION - 1.0);
        p.pressure = lungs_ * pressure;
        return p;
    }

private:
    static constexpr double BEAT = 0.5;                  // s, 120 beats a minute
    static constexpr double STEP = BEAT / 4.0;           // a sixteenth
    static constexpr double GLIDE = 0.025;               // s, the tongue from one vowel to the next
    static constexpr double ACCENT = 0.25, ACCENT_DECAY = 0.08; // a beat's push, and how fast it fades (s)
    static constexpr double CHEEK_PUSH = 0.3;            // the cheeks squeezing harder than the lungs blow
    static constexpr double TOOT_TENSION = 1.6;          // onto the second resonance (a sweep: 1.5 to 2)
    static constexpr double TOOT_PUSH = 0.1;
    static constexpr double TOOT_HOLD = 0.2; // s, the lips set while the air is stopped
    static constexpr std::array<double, 4> GROOVE{0.9, 0.15, 0.6, 0.2}; // the tongue on each sixteenth of a beat
    static constexpr std::array<double, 6> TOOTS{13.5, 14.5, 15.0, 16.25, 17.0, 28.5};
    static constexpr double START = 0.2, END = 29.4, RELEASE = 0.4; // s
    static constexpr double TONGUED = 0.003; // s, the breath let through by the tongue
    static constexpr double STOP = 0.015;    // s, the air stopped by the tongue around a toot
    static constexpr double CLOSING = 0.005; // s, the tongue closing on the air

    double lungs_, drone_;

    static bool in(double t, double from, double to) { return t >= from && t < to; }

    // a ramp from 0 to 1 between two times
    static double ramp(double t, double from, double to) { return std::clamp((t - from) / (to - from), 0.0, 1.0); }

    // the breath: tongued in, stopped for an instant around each toot, let go at the end
    static double breath(double t)
    {
        double on = ramp(t, START, START + TONGUED) * (1.0 - ramp(t, END, END + RELEASE));
        for (const double toot : TOOTS)
            for (const double edge : {toot, toot + TOOT_HOLD})
                if (in(t, edge - STOP, edge + TONGUED))
                    on *= std::max(1.0 - ramp(t, edge - STOP, edge - STOP + CLOSING), ramp(t, edge, edge + TONGUED));
        return on;
    }

    static bool grooving(double t) { return in(t, 5.0, 18.0) || in(t, 24.0, END); }

    // through the nose every two seconds, while grooving
    static bool breathing(double t)
    {
        if (!grooving(t))
            return false;
        const double since = std::fmod(t - 6.75 + 100.0 * 2.0, 2.0);
        return since < didgeridoo::INHALATION;
    }

    static double accents(double t)
    {
        if (!grooving(t))
            return 0.0;
        const double since = std::fmod(t, BEAT);
        return ACCENT * std::exp(-since / ACCENT_DECAY);
    }

    static double waver(double t)
    {
        return 0.012 * std::sin(2.0 * std::numbers::pi * 0.7 * t) + 0.008 * std::sin(2.0 * std::numbers::pi * 2.3 * t + 1.0);
    }

    static double tongue(double t)
    {
        if (t < 5.0) // slow vowel: 0.3 up to 0.9 and down to 0.2
            return t < 2.6 ? 0.3 + 0.6 * smooth(ramp(t, START, 2.6)) : 0.9 - 0.7 * smooth(ramp(t, 2.6, 5.0));
        if (breathing(t))
            return 0.0;
        if (grooving(t))
        {
            const double step = std::floor(t / STEP);
            const auto k = static_cast<std::size_t>(step) % GROOVE.size();
            const double from = GROOVE[(k + GROOVE.size() - 1) % GROOVE.size()], to = GROOVE[k];
            return from + (to - from) * ramp(t - step * STEP, 0.0, GLIDE);
        }
        // singing: the tongue drifting slowly
        return 0.5 + 0.3 * std::sin(2.0 * std::numbers::pi * 0.4 * (t - 18.0));
    }

    static double tension(double t)
    {
        for (const double toot : TOOTS)
            if (in(t, toot, toot + TOOT_HOLD))
            {
                return TOOT_TENSION;
            }
        return 1.0;
    }

    double voice(double t) const
    {
        const double fifth = drone_ * didgeridoo::SUNG_EXAMPLE_VOICE / didgeridoo::SUNG_EXAMPLE_DRONE;
        if (in(t, 18.5, 21.0))
            return fifth;
        if (in(t, 21.0, 22.0)) // up to the octave
            return fifth + (2.0 * drone_ - fifth) * smooth(ramp(t, 21.0, 21.3));
        if (in(t, 22.0, 23.6)) // a howl, up and back
            return fifth + (2.6 * drone_ - fifth) * std::sin(std::numbers::pi * ramp(t, 22.0, 23.6));
        return 0.0;
    }

    static double smooth(double x) { return x * x * (3.0 - 2.0 * x); }
};
} // namespace grms::tools
