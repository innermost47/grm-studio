// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What each delay of a room's network loses per pass, from the room's reverberation time at every frequency:
// -60 L / (fs T60) dB [JC91], L the pass's length with its loss filter's group delay, fitted by an absorption filter
// for the smallest relative T60 error [PVS19] (modules/reverb/absorption_filter_design.hpp), then lowered if the loop
// gain rises above MAX_LOOP_GAIN_DB anywhere. Each input diffuser's gain is [D97]'s, or less when its own ring would
// outlast a share of the room's. On the solver thread. Ported from GRM Monolith (RoomLossDesign).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>

#include "constants/room_tail.hpp"
#include "constants/rooms.hpp"
#include "models/absorption_settings.hpp"
#include "models/tail_network.hpp"
#include "modules/reverb/absorption_filter.hpp"
#include "modules/reverb/absorption_filter_design.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"
#include "scene/room/room_acoustics.hpp"

namespace grms
{
class TailLosses
{
public:
    using DesignTimes = GraphicEqualizerDesign::DesignGains;

    static constexpr double DECAY_DB = 60.0;

    // the room's reverberation time at each design point of the equalizer
    static DesignTimes reverb_times(const RoomAcoustics& acoustics)
    {
        DesignTimes times;
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            times[k] = acoustics.reverb_time(GraphicEqualizerDesign::frequency(k));
        return times;
    }

    // reads the network's delays, writes every delay's loss
    static void design(const DesignTimes& times, double sample_rate, TailNetwork& network)
    {
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            network.losses[i] = loss_of(times, network.line_lengths[i], sample_rate);
            network.decay_losses[i] = loss_of(times, network.decay_lengths[i], sample_rate);
        }
    }

    static void design_diffusers(const RoomAcoustics& acoustics, double sample_rate, TailNetwork& network)
    {
        double shortest = std::numeric_limits<double>::infinity();
        for (const double f : room_tail::BAND_CENTRES)
            shortest = std::min(shortest, acoustics.reverb_time(f));
        const double ring = room_tail::DIFFUSER_DECAY_SHARE * shortest;
        for (std::size_t d = 0; d < room_tail::DIFFUSERS; ++d)
        {
            const double delay = FeedbackDelayNetwork::diffuser_delay(d, sample_rate);
            const double limit = std::pow(10.0, -DECAY_DB / 20.0 * delay / (sample_rate * ring));
            network.diffuser_gains[d] = std::min(room_tail::DIFFUSER_GAINS[d], limit);
        }
    }

    // a delay's loop gain (dB), the highest over the audible range and up to Nyquist
    static double peak_db(const AbsorptionSettings& loss, double sample_rate)
    {
        const double top = room_tail::STABILITY_TOP_SHARE_OF_NYQUIST * 0.5 * sample_rate;
        double peak = -std::numeric_limits<double>::infinity();
        for (std::size_t k = 0; k < room_tail::STABILITY_CHECK_POINTS; ++k)
        {
            const double share = static_cast<double>(k) / static_cast<double>(room_tail::STABILITY_CHECK_POINTS - 1);
            const double f = room_tail::STABILITY_LOWEST * std::pow(top / room_tail::STABILITY_LOWEST, share);
            peak = std::max(peak, 20.0 * std::log10(loss.gain) +
                                      AbsorptionFilter::response_db(loss.pole, loss.eq, f, sample_rate));
        }
        return peak;
    }

private:
    // the loss of a delay of `length` samples. A pass through it lasts its length plus its loss filter's group delay
    // (Jot & Chaigne leave it out: small against a long line, not against the short lines of a small dead room): the
    // loss is designed for the pass as it lasts, again with the group delay of the filter just designed, until it
    // settles
    static AbsorptionSettings loss_of(const DesignTimes& times, int length, double sample_rate)
    {
        GraphicEqualizerDesign::DesignGains extra{}; // samples each pass adds, at each design point
        AbsorptionSettings loss;
        for (std::size_t round = 0; round < room_tail::GROUP_DELAY_ROUNDS; ++round)
        {
            loss = loss_for(times, length, extra, sample_rate);
            for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            {
                const double f = GraphicEqualizerDesign::frequency(k);
                extra[k] = std::max(0.0, AbsorptionFilter::group_delay(loss.pole, loss.eq, f, sample_rate));
            }
        }
        return loss;
    }

    static AbsorptionSettings loss_for(const DesignTimes& times, int length,
                                       const GraphicEqualizerDesign::DesignGains& extra, double sample_rate)
    {
        constexpr std::size_t POINTS = GraphicEqualizerDesign::POINTS;
        // the physical target at every design point
        GraphicEqualizerDesign::DesignGains pass, target;
        for (std::size_t k = 0; k < POINTS; ++k)
        {
            pass[k] = (length + extra[k]) / sample_rate;
            target[k] = std::min(-DECAY_DB * pass[k] / times[k], room_tail::MAX_LOOP_GAIN_DB);
        }

        AbsorptionSettings loss = AbsorptionFilterDesign::fit_relative(target, target, sample_rate);
        // the equalizer approximates its targets: lower the whole delay if it overshoots the ceiling anywhere
        const double overshoot = peak_db(loss, sample_rate) - room_tail::MAX_LOOP_GAIN_DB;
        if (overshoot > 0.0)
            loss.gain *= std::pow(10.0, -overshoot / 20.0);
        return loss;
    }
};
} // namespace grms
