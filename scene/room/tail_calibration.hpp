// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How loud a room's network rings, measured on its own impulse response, on the solver thread: it decays at the
// room's reverberation time T(f) (every delay loses what its length takes [JC91]), so at each frequency its output is
// read as a noise whose variance per sample is K(f) exp(-a n), a = ln(10^6) / (T fs), from the moment the input
// reaches the lines (past the diffusers) to the end. Its onset (the first passes, the decay all-passes filling) has
// no simple law, and in a small dead room it lasts as long as the decay itself: there the audible tail is the onset,
// and what comes after every echo has arrived lies 100 dB down. So K is the one that gives the tail its energy, all of
// it: each octave is cut from the spectrum of the whole response (kit/octave_band.hpp: the slower octaves would
// otherwise leak into the faster ones), and each output's energy from the entry to the end, over what a unit K would
// put there through the octave's weight, is its K; the two outputs' product, likewise, their covariance
// (models/tail_levels.hpp). The network is linear and every source enters it by the same input: what its impulse
// response gives holds for every sound.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/room_tail.hpp"
#include "kit/fft.hpp"
#include "kit/octave_band.hpp"
#include "models/tail_levels.hpp"
#include "models/tail_network.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "scene/room/room_acoustics.hpp"

namespace grms
{
class TailCalibration
{
public:
    // each output's K and their covariance by octave, per sample, for a unit impulse into the network at n = 0
    static TailLevels late_levels(const TailNetwork& network, const RoomAcoustics& acoustics, double sample_rate)
    {
        const auto entry = static_cast<std::size_t>(FeedbackDelayNetwork::input_delay(sample_rate));
        double slowest = 0.0;
        for (const double f : room_tail::BAND_CENTRES)
            slowest = std::max(slowest, acoustics.reverb_time(std::min(f, 0.5 * sample_rate)));
        const auto late = static_cast<std::size_t>(
            std::ceil(room_tail::CALIBRATION_LENGTH_IN_REVERB_TIMES * slowest * sample_rate));
        const std::size_t length = entry + late;
        // twice as long as the response: an octave's spread in time does not wrap around
        const std::size_t size = Fft::size_for(2 * length);

        // both outputs in one transform, the second as the imaginary part
        const std::array<std::vector<double>, 2> outputs = impulse_response(network, sample_rate, length);
        std::vector<std::complex<double>> spectrum(size);
        for (std::size_t n = 0; n < length; ++n)
            spectrum[n] = {outputs[0][n], outputs[1][n]};
        Fft::transform(spectrum, false);

        TailLevels levels;
        for (std::size_t b = 0; b < room_tail::BANDS; ++b)
        {
            const double centre = room_tail::BAND_CENTRES[b];
            const std::vector<std::complex<double>> band = OctaveBand::cut(spectrum, centre, sample_rate);
            double first = 0.0, second = 0.0, cross = 0.0;
            for (std::size_t n = entry; n < length; ++n)
            {
                first += band[n].real() * band[n].real();
                second += band[n].imag() * band[n].imag();
                cross += band[n].real() * band[n].imag();
            }
            // what a unit K holds there: sum_n exp(-a n) from the entry, through the weight
            double unit = 0.0;
            for (std::size_t k = 0; k < size; ++k)
            {
                const double f = OctaveBand::frequency(k, size, sample_rate);
                const double w = OctaveBand::weight(f, centre);
                if (w == 0.0)
                    continue;
                const double rate = DECAY_NEPERS / (acoustics.reverb_time(std::fabs(f)) * sample_rate);
                unit += w * w / static_cast<double>(size) * std::exp(-rate * static_cast<double>(entry)) *
                           (1.0 - std::exp(-rate * static_cast<double>(length - entry))) / (1.0 - std::exp(-rate));
            }
            if (unit > 0.0)
            {
                levels.first[b] = first / unit;
                levels.second[b] = second / unit;
                levels.cross[b] = cross / unit;
            }
        }
        return levels;
    }

    // ln(10^6): the energy of a decay falls by 60 dB over T
    static constexpr double DECAY_NEPERS = 6.0 * std::numbers::ln10;

private:
    static std::array<std::vector<double>, 2> impulse_response(const TailNetwork& network, double sample_rate,
                                                               std::size_t length)
    {
        int line_capacity = 0;
        for (const int l : network.line_lengths)
            line_capacity = std::max(line_capacity, l);
        FeedbackDelayNetwork fdn;
        fdn.apply(network);
        fdn.prepare(sample_rate, line_capacity, network.decay_lengths);
        std::array<std::vector<double>, 2> out{std::vector<double>(length), std::vector<double>(length)};
        for (std::size_t n = 0; n < length; ++n)
        {
            const FeedbackDelayNetwork::Outputs o = fdn.process(n == 0 ? 1.0 : 0.0);
            out[0][n] = o.first;
            out[1][n] = o.second;
        }
        return out;
    }
};
} // namespace grms
