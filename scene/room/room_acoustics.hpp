// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A shoebox room's statistical acoustics (H. Kuttruff, Room Acoustics): the equivalent absorption area A = sum of each
// face's area times its absorption (scene/room/room_absorption.hpp) plus the air's 4 m V (m the intensity attenuation
// per metre, twice the pressure's [BASS95]); Sabine's reverberation time T = 24 ln(10) V / (c A); the mean free path
// 4V/S; the reverberant energy of Hopkins-Stryker, 16 pi / A times a source's power, against the direct sound's at the
// reference distance (the critical distance is where both are equal: r_c^2 = A / (16 pi) for a source radiating
// alike everywhere).
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/rooms.hpp"
#include "models/air_conditions.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "modules/propagation/air_absorption.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "scene/room/room_absorption.hpp"

namespace grms
{
class RoomAcoustics
{
public:
    // holds both: they must outlive the acoustics
    RoomAcoustics(const ShoeboxRoom& room, const AirConditions& air) : room_(room), air_(air) {}

    double volume() const { return room_.size.x * room_.size.y * room_.size.z; }
    double surface() const
    {
        return 2.0 * (room_.size.x * room_.size.y + room_.size.x * room_.size.z + room_.size.y * room_.size.z);
    }
    double mean_free_path() const { return 4.0 * volume() / surface(); }
    double sound_speed() const { return SoundSpeed::of(air_); }

    double face_area(RoomFace face) const
    {
        switch (face)
        {
        case RoomFace::back:
        case RoomFace::front:
            return room_.size.y * room_.size.z;
        case RoomFace::right:
        case RoomFace::left:
            return room_.size.x * room_.size.z;
        default:
            return room_.size.x * room_.size.y;
        }
    }

    // m2
    double absorption_area(double frequency) const
    {
        double area = 0.0;
        for (std::size_t face = 0; face < rooms::FACES; ++face)
            area += face_area(static_cast<RoomFace>(face)) *
                    RoomAbsorption::of_face(room_, static_cast<RoomFace>(face), frequency);
        const double air = 2.0 * AirAbsorption::nepers_per_metre(frequency, air_);
        return area + 4.0 * air * volume();
    }

    // s
    double reverb_time(double frequency) const
    {
        return 24.0 * std::numbers::ln10 * volume() / (sound_speed() * absorption_area(frequency));
    }

    // the one number a room's reverberation time is told by: the mean of the mid octave bands [ISO3382] (s)
    double told_reverb_time() const
    {
        double sum = 0.0;
        for (const double band : rooms::MID_BANDS)
            sum += reverb_time(band);
        return sum / static_cast<double>(rooms::MID_BANDS.size());
    }

    // the reverberant energy for a source of unit power ratio (radiating alike everywhere, as on its axis), against
    // the direct sound's at the reference distance: 1 / r_c^2
    double reverberant_energy(double frequency) const
    {
        return 16.0 * std::numbers::pi / absorption_area(frequency);
    }

    double critical_distance(double frequency) const { return std::sqrt(1.0 / reverberant_energy(frequency)); }

    const ShoeboxRoom& room() const { return room_; }

private:
    const ShoeboxRoom& room_;
    const AirConditions& air_;
};
} // namespace grms
