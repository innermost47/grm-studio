// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan's pattern as it is played (GRM Hand Pan's PatternCompiler), solved off the audio thread: each hit a
// gesture on its beat, at the velocity of its circle, where it was drawn; the hits that share a field and a step are a
// flam, the loudest on the beat, each softer one a FLAM_GAP before the next. A muted hit strikes and presses; a harmonic
// strikes with the bend of the mode it keeps (-1 the octave, +1 the compound fifth); the finger either lays stays for
// the hit's length, then lifts (Anthony, 10/12/2026): within the loop, or after the pattern's end when the pattern is
// laid in a piece (session/conductor/song_compiler.hpp). The hands are not chosen here: a hit forced to a
// hand keeps it, the others are the player's to choose when played (instruments/handpan/handpan_player.hpp), the same
// player at the roll and at the keyboard, across all its hand pans (Anthony, 10/12/2026).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/parts.hpp"
#include "instruments/handpan/hit_place.hpp"
#include "models/handpan/pattern.hpp"
#include "models/part_gesture.hpp"

namespace grms::handpan
{
class PatternCompiler
{
public:
    // the MIDI velocity of a hit's circle (0..1)
    static int hit_velocity(double size)
    {
        const double share = std::clamp(size, 0.0, 1.0);
        return parts::HIT_VELOCITY_MIN +
               static_cast<int>(std::lround(share * (parts::HIT_VELOCITY_MAX - parts::HIT_VELOCITY_MIN)));
    }

    // the circle (0..1) of a hit struck at a MIDI velocity
    static double hit_size(int velocity)
    {
        return std::clamp(static_cast<double>(velocity - parts::HIT_VELOCITY_MIN) /
                              (parts::HIT_VELOCITY_MAX - parts::HIT_VELOCITY_MIN),
                          0.0, 1.0);
    }

    // the gestures of `pattern` on `instrument` of the session, a hand pan of these notes (the ding first), by beat (the
    // lifts first on a beat); a hit on a field it does not have, or past the pattern's end, is not played. Looped, a
    // lift past the pattern's end comes round to its start
    static std::vector<PartGesture> compile(const Pattern& pattern, const std::vector<int>& notes,
                                            std::size_t instrument, bool looped = true)
    {
        const std::vector<PatternHit>& hits = pattern.hits;
        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < hits.size(); ++i)
            if (hits[i].field >= 0 && hits[i].field < static_cast<int>(notes.size()) && hits[i].step >= 0 &&
                hits[i].step < pattern.step_count())
                order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            if (hits[a].step != hits[b].step)
                return hits[a].step < hits[b].step;
            if (hits[a].field != hits[b].field)
                return hits[a].field < hits[b].field;
            return hits[a].size > hits[b].size; // the loudest first: on the beat
        });

        std::vector<PartGesture> gestures;
        gestures.reserve(2 * order.size());
        int grace = 0; // the hit's place in its flam: the hits before it on the same field and step
        for (std::size_t k = 0; k < order.size(); ++k)
        {
            grace = k > 0 && same_place(hits[order[k - 1]], hits[order[k]]) ? grace + 1 : 0;
            const PatternHit& hit = hits[order[k]];
            const int note = notes[static_cast<std::size_t>(hit.field)];
            PartGesture played{hit.step * pattern.step_beats(), -grace * parts::FLAM_GAP, {}, static_cast<int>(order[k])};
            Gesture& g = played.gesture;
            g.instrument = instrument;
            g.note = note;
            g.velocity = hit_velocity(hit.size);
            g.kind = TouchKind::strike;
            g.point = HitPlace::field_place(hit.x, hit.y, hit.size);
            g.hand = hit.hand;
            if (hit.kind != HitKind::strike)
            {
                g.bend = bend_of(hit.kind);
                g.press = std::clamp(hit.press, 0.0, 1.0);
                g.held = true;
                gestures.push_back(lift(pattern, hit, instrument, note, looped));
                gestures.back().hit = static_cast<int>(order[k]);
            }
            gestures.push_back(played);
        }
        std::stable_sort(gestures.begin(), gestures.end(), [](const PartGesture& a, const PartGesture& b) {
            if (a.beat != b.beat)
                return a.beat < b.beat;
            return a.gesture.kind == TouchKind::lift && b.gesture.kind != TouchKind::lift;
        });
        return gestures;
    }

    // the bend that plays a hit: a harmonic's, the mode it keeps
    static double bend_of(HitKind kind)
    {
        switch (kind)
        {
        case HitKind::harmonic_octave:
            return -1.0;
        case HitKind::harmonic_fifth:
            return 1.0;
        default:
            return 0.0;
        }
    }

private:
    static bool same_place(const PatternHit& a, const PatternHit& b) { return a.step == b.step && a.field == b.field; }

    // the lift of the finger `hit` lays, its length later (within the loop when `looped`)
    static PartGesture lift(const Pattern& pattern, const PatternHit& hit, std::size_t instrument, int note,
                            bool looped)
    {
        const int later = hit.step + std::max(1, hit.length);
        const int end = looped ? later % pattern.step_count() : later;
        PartGesture lifted{end * pattern.step_beats(), 0.0, {}};
        lifted.gesture.instrument = instrument;
        lifted.gesture.note = note;
        lifted.gesture.kind = TouchKind::lift;
        return lifted;
    }
};
} // namespace grms::handpan
