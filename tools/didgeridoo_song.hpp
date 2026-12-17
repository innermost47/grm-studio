// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// grms::tools::DidgeridooSong: the listening performance of tools/render_didgeridoo.cpp written as a composer writes
// a didgeridoo part: the studio's profiles (instruments/didgeridoo/didgeridoo_profiles.hpp) laid on a blank part of
// nineteen bars of 4/4 at 120 beats a minute (38 s), played by its player
// (instruments/didgeridoo/part_performance.hpp):
//   bars 1-2    the attack, a slow vowel, a breath through the nose at each bar's end;
//   bars 3-8    the groove, breathing at each bar's end, toots on the last beats of bars 7 and 8;
//   bars 9-10   two dingo howls, a breath between them;
//   bars 11-12  a kookaburra, a breath after it;
//   bars 13-14  a growl, then barks on four beats;
//   bars 14-19  the groove again, singing a fifth above it twice, a train of toots, the breath let go, a pause from
//               which the part, looping, is attacked again.
// No one sings while breathing in: each call ends before the bar's breath begins.
#pragma once

#include <array>
#include <stdexcept>
#include <string>

#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_profiles.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "modules/feel/feel_profiles.hpp"

namespace grms::tools
{
class DidgeridooSong
{
public:
    static constexpr int BARS = 19;
    static constexpr double SECONDS_PER_BEAT = 0.5; // 120 beats a minute
    static constexpr double LENGTH = BARS * 4 * SECONDS_PER_BEAT; // s

    static didgeridoo::DidgeridooPart part()
    {
        const didgeridoo::DidgeridooFeel feel;
        didgeridoo::DidgeridooPart part = didgeridoo::DidgeridooLanes::blank("Listening", {}, BARS);
        for (const Passage& passage : PASSAGES)
        {
            const feel::FeelProfile* profile = didgeridoo::DidgeridooProfiles::named(passage.profile);
            if (profile == nullptr ||
                !feel::FeelProfiles::apply(part.lanes, feel, part.signature, *profile, knots(passage.from),
                                           knots(passage.to) - knots(passage.from)))
                throw std::logic_error(std::string("the song's \"") + passage.profile + "\" was refused");
        }
        return part;
    }

private:
    // a profile laid from one beat to another, in the order written
    struct Passage
    {
        const char* profile;
        double from, to; // beats
    };

    static constexpr std::array<Passage, 17> PASSAGES{{
        {"Slow vowel", 0.0, 8.0},
        {"Breathe each bar", 0.0, 8.0},
        {"Groove and breaths", 8.0, 32.0},
        {"Toots", 24.0, 32.0},
        {"Breathe each bar", 32.0, 40.0},
        {"Dingo howl", 32.0, 35.5},
        {"Dingo howl", 36.0, 39.5},
        {"Kookaburra", 40.0, 47.5},
        {"Breathe each bar", 44.0, 48.0},
        {"Growl", 48.0, 50.0},
        {"Barks", 50.0, 54.0},
        {"Groove and breaths", 54.0, 76.0},
        {"Sung fifth", 60.0, 63.5},
        {"Sung fifth", 64.0, 67.5},
        {"Toot train", 70.0, 74.0},
        {"Let go", 74.0, 75.5},
        {"Pause", 75.5, 76.0},
    }};

    static std::size_t knots(double beat) { return static_cast<std::size_t>(beat * feel::KNOTS_PER_BEAT); }
};
} // namespace grms::tools
