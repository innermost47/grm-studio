// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a source sends into its room's network (models/tail_send.hpp), on the solver thread: it enters t_i after its
// direct sound (scene/room/tail_shape_design.hpp), less the ear filters' latency, and carries the power it radiates
// over the whole sphere (scene/sources/radiated_power.hpp, H. Kuttruff, Room Acoustics: the reverberant energy grows
// with the source's power), band by band, through an absorption filter (modules/reverb/absorption_filter_design.hpp).
// The room's own shaping of the tail is the same for every source: it lies at the network's input
// (models/tail_shape.hpp).
#pragma once

#include <cmath>
#include <cstddef>

#include "models/tail_send.hpp"
#include "modules/reverb/absorption_filter_design.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_shape_design.hpp"
#include "scene/sources/radiated_power.hpp"

namespace grms
{
class TailSendDesign
{
public:
    // what the source sends, band by band: the power it radiates over the sphere (the same wherever it stands)
    static AbsorptionSettings shape(const RadiatedPower& power, double sample_rate)
    {
        GraphicEqualizerDesign::DesignGains db{};
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            db[k] = 10.0 * std::log10(power.at(GraphicEqualizerDesign::frequency(k)));
        return AbsorptionFilterDesign::fit(db, sample_rate);
    }

    // when it enters (samples): `distance` the direct sound's way (m), `mixing_time` s, `latency` the ear filters'
    // (samples)
    static double delay(const RoomAcoustics& acoustics, double distance, double mixing_time, double latency,
                        double sample_rate)
    {
        return distance / acoustics.sound_speed() * sample_rate + TailShapeDesign::entry(mixing_time, sample_rate) -
               latency;
    }

    static TailSend design(const RoomAcoustics& acoustics, const RadiatedPower& power, double distance,
                           double mixing_time, double latency, double sample_rate)
    {
        return {delay(acoustics, distance, mixing_time, latency, sample_rate), shape(power, sample_rate)};
    }
};
} // namespace grms
