// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo part as its player plays it (models/didgeridoo/playing.hpp): the lanes say what they mean to do
// (instruments/didgeridoo/didgeridoo_lanes.hpp), the player articulates it (constants/didgeridoo/articulation.hpp):
//   after a pause the breath is let through by the tongue at once, before one it is stopped;
//   around each toot the air is stopped for an instant, the lips set, the air let through again; a toot aims at the
//   bore's second resonance, the breath pushed into it;
//   before a breath through the nose the tongue glides to seal the mouth, the cheeks squeeze while it lasts, both let
//   go after it;
//   each call's folds close over a moment as it begins and part as it ends; the sung pitch counts from the drone,
//   held within a man's voice.
// Made off the audio thread (the lanes' edges found once); `at` neither allocates nor locks. The part loops.
#pragma once

#include <algorithm>
#include <cmath>
#include <utility>

#include "constants/didgeridoo/articulation.hpp"
#include "constants/didgeridoo/lanes.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_loop.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/didgeridoo/lip_calibration.hpp"
#include "models/didgeridoo/player_tuning.hpp"
#include "models/didgeridoo/playing.hpp"
#include "modules/feel/feel_curve.hpp"
#include "modules/feel/feel_edges.hpp"

namespace grms::didgeridoo
{
class PartPerformance
{
public:
    using Lane = DidgeridooLanes::Lane;

    PartPerformance(DidgeridooPart part, const PlayerTuning& tuning)
        : part_(std::move(part)), edges_(part_.lanes, DidgeridooLanes::specs()), tuning_(tuning)
    {
    }

    // what the player in front of this bore, with these lips, knows of it
    static PlayerTuning tuning(const DidgeridooModel& model, const LipCalibration& lips)
    {
        return {lips.lung_pressure, DidgeridooLoop::first_mode(model.bore) * PLAYING_ABOVE_RESONANCE,
                TOOT_AIM * DidgeridooLoop::second_to_first(model.bore)};
    }

    const DidgeridooPart& part() const { return part_; }

    // what the player does at `beat` (quarter notes from the part's start, any: it loops), at a tempo of
    // `seconds_per_beat`
    Playing at(double beat, double seconds_per_beat) const
    {
        const Moment m{beat * feel::KNOTS_PER_BEAT, feel::KNOTS_PER_BEAT / seconds_per_beat};
        Playing p;
        const double toot = value(Lane::toot, m);
        p.tension = (1.0 + toot * (tuning_.toot_tension - 1.0)) * (1.0 + LIPS_BEND * value(Lane::lips, m));
        p.cheeks = value(Lane::nose, m) > 0.0;
        const double cheeks = p.cheeks ? 1.0 : std::max(ramp(1.0 - until(Lane::nose, m) / GLIDE),
                                                        ramp(1.0 - since(Lane::nose, m) / GLIDE));
        p.tongue = (1.0 - cheeks) * value(Lane::vowel, m);
        const double voice = value(Lane::voice, m);
        if (voice > 0.0)
        {
            p.voice = std::clamp(tuning_.drone * std::exp2(value(Lane::pitch, m) / 12.0), MALE_PHONATION.low,
                                 MALE_PHONATION.high);
            p.voice_depth =
                voice * ramp(since(Lane::voice, m) / VOICE_ONSET) * ramp(until(Lane::voice, m) / VOICE_ONSET);
        }
        const double breath = value(Lane::breath, m);
        if (breath > 0.0)
        {
            // tongued in after a pause, stopped before the next; the air stopped around each toot's edges
            const double tongued = ramp(since(Lane::breath, m) / TONGUED) * ramp(until(Lane::breath, m) / CLOSING) *
                                   ramp(since(Lane::toot, m) / TONGUED) *
                                   (1.0 - ramp((STOP - until(Lane::toot, m)) / CLOSING));
            p.pressure = tuning_.lungs * breath * tongued * (1.0 + TOOT_PUSH * toot) * (1.0 + CHEEK_PUSH * cheeks);
        }
        return p;
    }

private:
    // a moment of the part: where, in knots, and how many knots a second
    struct Moment
    {
        double knot;
        double knots_per_second;
    };

    static double ramp(double x) { return std::clamp(x, 0.0, 1.0); }

    double value(Lane lane, const Moment& m) const
    {
        return feel::FeelCurve::at(part_.lanes.knots[lane], DidgeridooLanes::specs()[lane], m.knot);
    }

    // seconds since the lane last changed, and until it next does (infinite if it never does)
    double since(Lane lane, const Moment& m) const { return edges_.since(lane, m.knot) / m.knots_per_second; }
    double until(Lane lane, const Moment& m) const { return edges_.until(lane, m.knot) / m.knots_per_second; }

    DidgeridooPart part_;
    feel::FeelEdges edges_;
    PlayerTuning tuning_;
};
} // namespace grms::didgeridoo
