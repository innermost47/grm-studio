// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// grms::tools::DidgeridooScore: a performance for tools/render_didgeridoo.cpp, what the player does at each moment
// (models/didgeridoo/playing.hpp), over about forty seconds:
//   0-5 s      the attack, a slow vowel, low-high-low;
//   5-12 s     a groove of the tongue on sixteenths, accents on the beats;
//   12-15.5 s  the groove with toots, the lips tightened onto the second resonance;
//   15.5-20 s  two dingo howls: the voice gliding up into falsetto, held with a vibrato, falling away, the lips
//              lipping down under it [W24];
//   20-24 s    a kookaburra: a cackle of short sung syllables climbing, then a chuckle falling;
//   24-27 s    barks, a growl between them;
//   27-38 s    the groove again, singing a fifth above it [W24], toots, the breath let go.
// A breath through the nose about every two seconds, between the calls (no one sings while breathing in): the cheeks
// blowing for 0.2 s [T06], the low tongue sealing the mouth, an accent [W24]; what the lungs gave is drawn back
// (instruments/didgeridoo/nose_breath.hpp).
// The calls are the voice's glides heard through the lips: "the heterodyne frequencies also glide, some in either
// direction ... often used to imitate the cries of animals" [W24]; every sung pitch lies within a man's phonation
// [HDP71]. Every note is attacked as players attack it, the breath let through at once by the tongue (the loop,
// blown up slowly with the tongue high, settles instead on the second resonance with the lips barely moving: a regime
// no player keeps), and each toot is tongued in and out, the air stopped for an instant. The pressure wavers a
// little, as a player's does (slow sines, a choice). Everything else is the loop's.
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
    static constexpr double LENGTH = 38.0; // s

    // `lungs`: the pressure the calibrated player blows (Pa); `drone`: the drone it plays (Hz); `second_to_first`:
    // where the bore's second resonance stands over its first, the one a toot aims at
    DidgeridooScore(double lungs, double drone, double second_to_first)
        : lungs_(lungs), drone_(drone), toot_tension_(TOOT_AIM * second_to_first)
    {
    }

    didgeridoo::Playing at(double t) const
    {
        didgeridoo::Playing p;
        p.tongue = tongue(t);
        p.tension = tension(t);
        p.cheeks = breathing(t);
        const Call c = call(t);
        if (c.pitch > 0.0)
            p.voice = std::clamp(c.pitch, didgeridoo::MALE_PHONATION.low, didgeridoo::MALE_PHONATION.high);
        p.voice_depth = c.depth;
        double pressure = breath(t) * (1.0 + accents(t) + c.push + waver(t)) * (1.0 + CHEEK_PUSH * cheeks(t));
        if (p.tension > 1.0)
            pressure *= 1.0 + TOOT_PUSH * (p.tension - 1.0) / (toot_tension_ - 1.0);
        p.pressure = lungs_ * pressure;
        return p;
    }

private:
    // what the voice does at a moment: its pitch (0: silent), how far the folds close, the push of the breath with it
    struct Call
    {
        double pitch = 0.0;
        double depth = 1.0;
        double push = 0.0;
    };

    static constexpr double PI = std::numbers::pi;
    static constexpr double BEAT = 0.5;                         // s, 120 beats a minute
    static constexpr double STEP = BEAT / 4.0;                  // a sixteenth
    static constexpr double GLIDE = 0.025;                      // s, the tongue from one vowel to the next
    static constexpr double ACCENT = 0.25, ACCENT_DECAY = 0.08; // a beat's push, and how fast it fades (s)
    static constexpr double CHEEK_PUSH = 0.3;                   // the cheeks squeezing harder than the lungs blow
    // a toot's tension over the second resonance's ratio: on the calibration bore (f2 = 2.78 f1) a sweep found 1.5 to
    // 2 lands on it, 1.6 taken; the player aims at the second resonance of every bore the same way
    static constexpr double TOOT_AIM = 1.6 / 2.78;
    static constexpr double TOOT_PUSH = 0.1;
    static constexpr double TOOT_HOLD = 0.2; // s, the lips set while the air is stopped
    static constexpr std::array<double, 4> GROOVE{0.9, 0.15, 0.6, 0.2}; // the tongue on each sixteenth of a beat
    static constexpr std::array<double, 7> TOOTS{12.5, 13.5, 14.0, 15.0, 35.0, 36.0, 37.0};
    static constexpr double START = 0.2, END = 37.4, RELEASE = 0.4; // s
    static constexpr double TONGUED = 0.003; // s, the breath let through by the tongue
    static constexpr double STOP = 0.015;    // s, the air stopped by the tongue around a toot
    static constexpr double CLOSING = 0.005; // s, the tongue closing on the air
    static constexpr double VOICE_ONSET = 0.03; // s, the folds coming together or apart (a choice)

    // the howls: when, how long; the voice from low into falsetto and down; the vibrato; the lips lipped down
    static constexpr std::array<double, 2> HOWLS{15.8, 18.1};
    static constexpr double HOWL = 1.9;                                            // s
    static constexpr double HOWL_LOW = 170.0, HOWL_HIGH = 560.0, HOWL_END = 250.0; // Hz
    static constexpr double VIBRATO = 5.5, VIBRATO_DEPTH = 0.025;                  // Hz, fraction of the pitch
    static constexpr double LIPPED_DOWN = 0.97; // the lips' tension under the howl's top
    // the kookaburra: syllables at 8 a second, climbing from 360 to 640 Hz, then a chuckle falling to 300 Hz
    static constexpr double CACKLE = 20.25, CACKLE_TOP = 22.2, CHUCKLE_END = 23.8; // s
    static constexpr double SYLLABLE = 0.125;                                      // s
    static constexpr double CACKLE_LOW = 360.0, CACKLE_HIGH = 640.0, CHUCKLE_LOW = 300.0; // Hz
    // the barks: short, falling, the breath pushed; a growl between them
    static constexpr std::array<double, 4> BARKS{24.3, 24.75, 25.7, 26.1};
    static constexpr double BARK = 0.18, BARK_HIGH = 330.0, BARK_LOW = 190.0, BARK_PUSH = 0.4;
    static constexpr double GROWL_FROM = 24.2, GROWL_TO = 26.6, GROWL_DEPTH = 0.45, GROWL_ABOVE = 1.25;
    // singing over the last groove, a breath between its two phrases
    static constexpr std::array<double, 2> SUNG_FROM{29.0, 31.0};
    static constexpr std::array<double, 2> SUNG_TO{30.7, 32.7};
    // the breaths, each between two calls, off the beats
    static constexpr std::array<double, 18> BREATHS{2.75,  4.75,  6.75,  8.75,  10.75, 12.75, 14.55, 17.8,  20.02,
                                                    23.85, 26.65, 28.75, 30.75, 32.75, 34.6,  35.6,  36.6,  37.2};

    double lungs_, drone_, toot_tension_;

    static bool in(double t, double from, double to) { return t >= from && t < to; }

    // a ramp from 0 to 1 between two times
    static double ramp(double t, double from, double to) { return std::clamp((t - from) / (to - from), 0.0, 1.0); }

    static double smooth(double x) { return x * x * (3.0 - 2.0 * x); }

    // from `from` to `to` along a ramp from 0 to 1, evenly in pitch
    static double glide(double from, double to, double x) { return from * std::pow(to / from, x); }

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

    static bool grooving(double t) { return in(t, 5.0, 15.5) || in(t, 27.0, END); }

    static bool breathing(double t)
    {
        return std::any_of(BREATHS.begin(), BREATHS.end(),
                           [t](double breath) { return in(t, breath, breath + didgeridoo::INHALATION); });
    }

    // how far the cheeks have taken over, from 0 to 1: the tongue gliding back to seal the mouth before the breath,
    // the cheeks squeezing in as it starts, both let go as it ends
    static double cheeks(double t)
    {
        double most = 0.0;
        for (const double b : BREATHS)
        {
            const double end = b + didgeridoo::INHALATION;
            most = std::max(most, ramp(t, b - GLIDE, b) * (1.0 - ramp(t, end, end + GLIDE)));
        }
        return most;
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
        return 0.012 * std::sin(2.0 * PI * 0.7 * t) + 0.008 * std::sin(2.0 * PI * 2.3 * t + 1.0);
    }

    static double tongue(double t) { return (1.0 - cheeks(t)) * vowel(t); }

    // where the tongue is for the vowel played
    static double vowel(double t)
    {
        if (t < 5.0) // slow vowel: 0.3 up to 0.9 and down to 0.2
            return t < 2.6 ? 0.3 + 0.6 * smooth(ramp(t, START, 2.6)) : 0.9 - 0.7 * smooth(ramp(t, 2.6, 5.0));
        if (grooving(t))
        {
            const double step = std::floor(t / STEP);
            const auto k = static_cast<std::size_t>(step) % GROOVE.size();
            const double from = GROOVE[(k + GROOVE.size() - 1) % GROOVE.size()], to = GROOVE[k];
            return from + (to - from) * ramp(t - step * STEP, 0.0, GLIDE);
        }
        if (in(t, CACKLE, CHUCKLE_END)) // a flick of the tongue on each syllable, high then low: "ka"
            return 0.5 + 0.3 * std::cos(2.0 * PI * (t - CACKLE) / SYLLABLE);
        for (const double bark : BARKS) // "wof": high, then low
            if (in(t, bark, bark + BARK))
                return 0.9 - 0.7 * smooth(ramp(t, bark, bark + BARK));
        // the howls and the growl: the tongue drifting slowly
        return 0.5 + 0.3 * std::sin(2.0 * PI * 0.4 * (t - 15.5));
    }

    double tension(double t) const
    {
        for (const double toot : TOOTS)
            if (in(t, toot, toot + TOOT_HOLD))
                return toot_tension_;
        for (const double howl : HOWLS) // lipped down under the howl's top
            if (in(t, howl, howl + HOWL))
                return 1.0 - (1.0 - LIPPED_DOWN) * std::sin(PI * ramp(t, howl, howl + HOWL));
        return 1.0;
    }

    // the voice: each call's folds closing harder over VOICE_ONSET as it begins, softer as it ends
    Call call(double t) const
    {
        for (const double howl : HOWLS)
            if (in(t, howl, howl + HOWL))
                return voiced(howling(t - howl), t, howl, howl + HOWL);
        if (in(t, CACKLE, CHUCKLE_END))
            return cackling(t);
        for (const double bark : BARKS)
            if (in(t, bark, bark + BARK)) // out of the growl and back into it
            {
                const double x = ramp(t, bark, bark + BARK);
                return {glide(BARK_HIGH, BARK_LOW, smooth(x)), GROWL_DEPTH + (1.0 - GROWL_DEPTH) * std::sin(PI * x),
                        BARK_PUSH * std::sin(PI * x)};
            }
        if (in(t, GROWL_FROM, GROWL_TO)) // the voice a little above the drone, the folds half closing
            return voiced({GROWL_ABOVE * drone_ * (1.0 + 0.03 * std::sin(2.0 * PI * 3.0 * t)), GROWL_DEPTH, 0.0}, t,
                          GROWL_FROM, GROWL_TO);
        for (std::size_t phrase = 0; phrase < SUNG_FROM.size(); ++phrase) // a fifth above [W24]
            if (in(t, SUNG_FROM[phrase], SUNG_TO[phrase]))
                return voiced({drone_ * didgeridoo::SUNG_EXAMPLE_VOICE / didgeridoo::SUNG_EXAMPLE_DRONE, 1.0, 0.0},
                              t, SUNG_FROM[phrase], SUNG_TO[phrase]);
        return {};
    }

    static Call voiced(Call c, double t, double from, double to)
    {
        c.depth *= ramp(t, from, from + VOICE_ONSET) * (1.0 - ramp(t, to - VOICE_ONSET, to));
        return c;
    }

    // up in a third of the howl, held, then falling away; the folds closing harder as it swells
    static Call howling(double since)
    {
        const double rise = HOWL / 3.0, fall = HOWL * 0.6;
        double pitch = HOWL_HIGH;
        if (since < rise)
            pitch = glide(HOWL_LOW, HOWL_HIGH, smooth(since / rise));
        else if (since >= fall)
            pitch = glide(HOWL_HIGH, HOWL_END, smooth((since - fall) / (HOWL - fall)));
        const double vibrato =
            1.0 + VIBRATO_DEPTH * ramp(since, rise * 0.5, rise) * std::sin(2.0 * PI * VIBRATO * since);
        const double swell = std::sin(PI * since / HOWL);
        return {pitch * vibrato, 0.6 + 0.4 * swell, 0.15 * swell};
    }

    // syllables climbing to the top of the cackle, then a chuckle falling; each one voiced in a burst that bends up
    // and back, as a laugh does
    static Call cackling(double t)
    {
        const double syllable = std::fmod(t - CACKLE, SYLLABLE) / SYLLABLE;
        const double burst = std::pow(std::sin(PI * std::min(syllable / 0.7, 1.0)), 2.0);
        const double pitch = t < CACKLE_TOP ? glide(CACKLE_LOW, CACKLE_HIGH, ramp(t, CACKLE, CACKLE_TOP))
                                            : glide(CACKLE_HIGH, CHUCKLE_LOW, ramp(t, CACKLE_TOP, CHUCKLE_END));
        return {pitch * (1.0 + 0.08 * std::sin(PI * syllable)), burst, 0.3 * burst};
    }
};
} // namespace grms::tools
