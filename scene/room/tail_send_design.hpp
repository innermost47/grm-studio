// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a source sends into its room's network (models/tail_send.hpp), on the solver thread. It carries the power the
// source radiates over the whole sphere (scene/sources/radiated_power.hpp, H. Kuttruff, Room Acoustics: the
// reverberant energy grows with the source's power), band by band, through an absorption filter
// (modules/reverb/absorption_filter_design.hpp). The room's own shaping of the tail is the same for every source: it
// lies at the network's input (models/tail_shape.hpp), made for a tail heard from the mixing time t_m after the direct
// sound (scene/room/tail_shape_design.hpp).
//
// The tail takes over where the source's paths end, its transition t_x: t_m, or earlier when the source's path budget
// ran out first (scene/scene_designer.hpp). It then carries Sabine's reverberant energy from t_x, which the decay
// e^(-a t), a = 6 ln 10 / T(f), makes e^(a (t_m - t_x)) times what the shaping gives from t_m: 60 (t_m - t_x) / T(f)
// dB more. The send enters so that the tail is heard from t_x, or as early as the network's input diffusers and the
// ear filters' latency allow when t_x is earlier still: the energy is then all there, a little later.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "models/tail_send.hpp"
#include "modules/reverb/absorption_filter_design.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_shape_design.hpp"
#include "scene/sources/radiated_power.hpp"

namespace grms
{
class TailSendDesign
{
public:
    using Gains = GraphicEqualizerDesign::DesignGains;

    // the power a source radiates over the sphere, in dB, on the design's grid: the same wherever it stands (long:
    // once per directivity)
    static Gains radiated(const RadiatedPower& power)
    {
        Gains db{};
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            db[k] = 10.0 * std::log10(power.at(GraphicEqualizerDesign::frequency(k)));
        return db;
    }

    // when the tail is heard, after the direct sound (s): from `transition`, or the earliest the send can enter for
    // a direct sound `distance` metres long and ear filters `latency` samples late
    static double entry(const RoomAcoustics& acoustics, double distance, double transition, double latency,
                        double sample_rate)
    {
        const double earliest = (1.0 + FeedbackDelayNetwork::input_delay(sample_rate) + latency) / sample_rate -
                                distance / acoustics.sound_speed();
        return std::max(transition, earliest);
    }

    // `radiated` (dB) sent by a source whose direct sound is `distance` metres long, its tail taking over at
    // `transition` (s after the direct sound, t_m at most); `latency`: the ear filters' (samples)
    static TailSend design(const RoomAcoustics& acoustics, const Gains& radiated, double distance, double mixing_time,
                           double transition, double latency, double sample_rate)
    {
        const double heard = entry(acoustics, distance, transition, latency, sample_rate);
        Gains db = radiated;
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            db[k] += 60.0 * (mixing_time - transition) / acoustics.reverb_time(GraphicEqualizerDesign::frequency(k));
        TailSend send;
        send.delay = distance / acoustics.sound_speed() * sample_rate + TailShapeDesign::entry(heard, sample_rate) -
                     latency;
        send.shape = AbsorptionFilterDesign::fit(db, sample_rate);
        return send;
    }
};
} // namespace grms
