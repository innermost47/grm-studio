// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The feedback delay network of a room (models/tail_network.hpp), on the solver thread: its delays
// (scene/room/tail_delays.hpp), then what each loses (scene/room/tail_losses.hpp).
#pragma once

#include "models/tail_network.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_delays.hpp"
#include "scene/room/tail_losses.hpp"

namespace grms
{
class TailNetworkDesign
{
public:
    static TailNetwork design(const RoomAcoustics& acoustics, double sample_rate)
    {
        TailNetwork network;
        network.line_lengths = TailDelays::lines(acoustics.mean_free_path(), acoustics.sound_speed(), sample_rate);
        network.decay_lengths = TailDelays::decays(
            network.line_lengths,
            TailDelays::required_order(TailDelays::longest_reverb_time(acoustics), sample_rate));
        TailLosses::design(TailLosses::reverb_times(acoustics), sample_rate, network);
        TailLosses::design_diffusers(acoustics, sample_rate, network);
        return network;
    }
};
} // namespace grms
