// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel profiles the studio offers for the didgeridoo (models/feel/feel_profile.hpp), the gestures of the listening
// performance of 16b' (constants/didgeridoo/calls.hpp, shapes.hpp) made recipes a composer writes on a span and tunes:
//   Drone               the drone held, nothing else (every lane back to rest);
//   Slow vowel          the tongue low, high, low across the span;
//   Groove              the tongue's di-ri on the quarters of each beat, the breath pushed on the beats;
//   Groove and breaths  the groove, a breath through the nose before each bar (circular breathing);
//   Wah groove          the tongue low to high each beat, accents;
//   Offbeat groove      the di-ri, the breath pushed between the beats;
//   Triplet groove      the tongue's di-ri-di on the thirds of each beat, the breath pushed on each third;
//   Shuffle groove      the di-ri, the breath pushed on the first and last thirds of each beat;
//   Toots               a toot on each bar's last beat;
//   Toot train          a toot on each beat;
//   Dingo howl          the voice gliding up into falsetto and settling, the lips lipped down under it, the breath
//                       swelling with it;
//   Kookaburra          syllables climbing then falling, a flick of the tongue on each, the breath bursting with them;
//   Barks               a bark on each beat, falling, the breath pushed with each;
//   Growl               the voice a little above the drone, the folds half closing;
//   Sung fifth          singing a fifth above [W24];
//   Beats, Offbeats, Eighths, Triplets, Shuffle, Sixteenths   the breath alone pushed on the beats, between them, on
//                       both, on each third, on the first and last thirds, on each quarter (Anthony, 17/12/2026);
//   Pause               silence: the next note attacked afresh;
//   Let go              the breath falling away to silence;
//   Swell               the breath rising and falling back;
//   Breathe each bar, Breathe every other bar   a breath through the nose before the bar;
//   Wandering           the tongue and the lips drifting slowly, the breath wavering.
// Sung pitches are written as semitones over the drone a player usually plays (70 Hz [T06]), so that a call keeps its
// shape over every bore.
#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "constants/didgeridoo/calls.hpp"
#include "constants/didgeridoo/lanes.hpp"
#include "constants/didgeridoo/player.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "models/feel/feel_profile.hpp"

namespace grms::didgeridoo
{
class DidgeridooProfiles
{
public:
    using Lane = DidgeridooLanes::Lane;

    static const std::vector<feel::FeelProfile>& all()
    {
        static const std::vector<feel::FeelProfile> profiles = made();
        return profiles;
    }

    // the profile called `name`, if there is one
    static const feel::FeelProfile* named(std::string_view name)
    {
        for (const feel::FeelProfile& profile : all())
            if (profile.name == name)
                return &profile;
        return nullptr;
    }

    // a recipe of `shape` on `lane` from `from` to `to`, in the lane's own values
    static feel::LaneRecipe on(Lane lane, const char* shape, double from, double to)
    {
        feel::LaneRecipe r;
        r.lane = lane;
        r.shape = shape;
        r.start = share(lane, from);
        r.end = share(lane, to);
        return r;
    }

    // semitones of `pitch` (Hz) over the drone a player usually plays
    static double semitones(double pitch) { return 12.0 * std::log2(pitch / USUAL_DRONE); }

private:
    static constexpr double OWN_BREATH = 1.0;

    static double share(Lane lane, double value)
    {
        const feel::LaneSpec& spec = DidgeridooLanes::specs()[lane];
        return (value - spec.low) / (spec.high - spec.low);
    }

    static feel::LaneRecipe flat(Lane lane, double value) { return on(lane, "Flat", value, value); }

    // the breath following the voice, pushed by `push` of the player's own at a voice of 1
    static feel::LaneRecipe pushed_by_voice(double push)
    {
        feel::LaneRecipe r = flat(Lane::breath, OWN_BREATH);
        r.source = Lane::voice;
        const feel::LaneSpec& breath = DidgeridooLanes::specs()[Lane::breath];
        r.link = push * OWN_BREATH / (breath.high - breath.low);
        return r;
    }

    static feel::LaneRecipe accents(const char* shape)
    {
        return on(Lane::breath, shape, OWN_BREATH, OWN_BREATH * (1.0 + ACCENT));
    }

    static feel::FeelProfile profile(std::string name, std::vector<feel::LaneRecipe> recipes)
    {
        return {std::move(name), "didgeridoo", std::move(recipes)};
    }

    static std::vector<feel::FeelProfile> made()
    {
        const feel::LaneRecipe groove = on(Lane::vowel, "Di-ri", 0.0, 1.0);
        feel::LaneRecipe lipped = on(Lane::lips, "Swell", 0.0, -1.0);
        feel::LaneRecipe wavering = flat(Lane::breath, OWN_BREATH);
        wavering.variation = 0.3;
        wavering.smooth = 0.8;
        return {
            profile("Drone", {flat(Lane::breath, OWN_BREATH), flat(Lane::vowel, VOWEL_NEUTRAL), flat(Lane::lips, 0.0),
                              flat(Lane::toot, 0.0), flat(Lane::voice, 0.0), flat(Lane::nose, 0.0)}),
            profile("Slow vowel", {on(Lane::vowel, "Swell", 0.3, 0.9)}),
            profile("Groove", {groove, accents("Accents")}),
            profile("Groove and breaths", {groove, accents("Accents"), on(Lane::nose, "Bar end", 0.0, 1.0)}),
            profile("Wah groove", {on(Lane::vowel, "Wah", 0.2, 0.9), accents("Accents")}),
            profile("Offbeat groove", {groove, accents("Offbeat accents")}),
            profile("Triplet groove", {on(Lane::vowel, "Di-ri triplets", 0.0, 1.0), accents("Triplet accents")}),
            profile("Shuffle groove", {groove, accents("Shuffle accents")}),
            profile("Toots", {on(Lane::toot, "Bar end", 0.0, 1.0)}),
            profile("Toot train", {on(Lane::toot, "Beats", 0.0, 1.0)}),
            profile("Dingo howl", {on(Lane::voice, "Howl", 0.0, 1.0),
                                   on(Lane::pitch, "Howl", semitones(HOWL_LOW), semitones(HOWL_HIGH)), lipped,
                                   pushed_by_voice(HOWL_PUSH)}),
            profile("Kookaburra", {on(Lane::voice, "Syllables", 0.0, 1.0),
                                   on(Lane::pitch, "Climb and fall", semitones(CHUCKLE_LOW), semitones(CACKLE_HIGH)),
                                   on(Lane::vowel, "Ka", 0.2, 0.8), pushed_by_voice(CACKLE_PUSH)}),
            profile("Barks", {on(Lane::voice, "Barks", 0.0, 1.0),
                              on(Lane::pitch, "Barks", semitones(BARK_LOW), semitones(BARK_HIGH)),
                              pushed_by_voice(BARK_PUSH)}),
            profile("Growl", {flat(Lane::voice, GROWL_DEPTH), flat(Lane::pitch, 12.0 * std::log2(GROWL_ABOVE))}),
            profile("Sung fifth", {flat(Lane::voice, 1.0), flat(Lane::pitch, PITCH_NEUTRAL)}),
            profile("Beats", {accents("Accents")}),
            profile("Offbeats", {accents("Offbeat accents")}),
            profile("Eighths", {accents("Eighth accents")}),
            profile("Triplets", {accents("Triplet accents")}),
            profile("Shuffle", {accents("Shuffle accents")}),
            profile("Sixteenths", {accents("Sixteenth accents")}),
            profile("Pause", {flat(Lane::breath, 0.0)}),
            profile("Let go", {on(Lane::breath, "Fall", 0.0, OWN_BREATH)}),
            profile("Swell", {on(Lane::breath, "Swell", OWN_BREATH, BREATH_MOST * 0.75)}),
            profile("Breathe each bar", {on(Lane::nose, "Bar end", 0.0, 1.0)}),
            profile("Breathe every other bar", {on(Lane::nose, "Every other bar", 0.0, 1.0)}),
            profile("Wandering", {on(Lane::vowel, "Drift", 0.2, 0.8), on(Lane::lips, "Drift", -0.3, 0.3), wavering}),
        };
    }
};
} // namespace grms::didgeridoo
