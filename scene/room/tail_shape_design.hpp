// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a room shapes what enters its network (models/tail_shape.hpp), on the solver thread. The reverberant field of a
// source radiating alike everywhere carries 16 pi / A of the direct sound's energy at the reference distance
// (scene/room/room_acoustics.hpp), spread over a decay that starts with the direct sound: per sample E a exp(-a t),
// a = ln(10^6) / (T fs). The image sources play it until the mixing time t_m (scene/room/mixing_time.hpp); the tail
// plays the rest: a source enters the network t_i = t_m - d_n after its direct sound, d_n the network's input delay
// (its diffusers), so that it reaches the lines at t_m (scene/room/tail_send_design.hpp). The network rings at
// K exp(-a n) per unit sent, n counted from the entry (scene/room/tail_calibration.hpp: the mean of its two outputs,
// which the ear filters bring to the same power; K by octave, a smooth curve between them: kit/octave_curve.hpp); it
// must ring at E a exp(-a (t_i + n)): its power gain is E a exp(-a t_i) / K, the same for every source. In a small
// dead room the bass then stands 50 dB above the treble, in a large room the air sinks the top octaves by as much:
// the gain is split into identical stages that each span no more than an equalizer meets, each an absorption filter
// (modules/reverb/absorption_filter_design.hpp), what lies further below the loudest held there.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>

#include "constants/room_tail.hpp"
#include "kit/octave_curve.hpp"
#include "models/tail_levels.hpp"
#include "models/tail_shape.hpp"
#include "modules/reverb/absorption_filter_design.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_calibration.hpp"

namespace grms
{
class TailShapeDesign
{
public:
    // t_i: how long after its direct sound a source enters the network (samples)
    static double entry(double mixing_time, double sample_rate)
    {
        return mixing_time * sample_rate - FeedbackDelayNetwork::input_delay(sample_rate);
    }

    static TailShape design(const RoomAcoustics& acoustics, const TailLevels& levels, double mixing_time,
                            double sample_rate)
    {
        // log K by octave, up to the last octave below Nyquist
        const std::size_t measured = levels.measured();
        std::array<double, room_tail::BANDS> log_levels{};
        for (std::size_t b = 0; b < measured; ++b)
            log_levels[b] = std::log(levels.mean(b));

        const double t_i = entry(mixing_time, sample_rate);
        GraphicEqualizerDesign::DesignGains db{};
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
        {
            const double f = GraphicEqualizerDesign::frequency(k);
            const double level = std::exp(OctaveCurve::at(std::span<const double>(log_levels.data(), measured),
                                                           room_tail::BAND_CENTRES[0], f));
            const double rate = TailCalibration::DECAY_NEPERS / (acoustics.reverb_time(f) * sample_rate);
            db[k] = 10.0 * std::log10(acoustics.reverberant_energy(f) * rate * std::exp(-rate * t_i) / level);
        }

        const double loudest = *std::max_element(db.begin(), db.end());
        const double floor = loudest - room_tail::SHAPE_STAGE_SPAN_DB * room_tail::MAX_SHAPE_STAGES;
        double quietest = loudest;
        for (double& d : db)
            quietest = std::min(quietest, d = std::max(d, floor));

        TailShape shape;
        shape.count = std::max<std::size_t>(
            1, static_cast<std::size_t>(std::ceil((loudest - quietest) / room_tail::SHAPE_STAGE_SPAN_DB)));
        for (double& d : db)
            d /= static_cast<double>(shape.count);
        shape.stage = AbsorptionFilterDesign::fit(db, sample_rate);
        return shape;
    }
};
} // namespace grms
