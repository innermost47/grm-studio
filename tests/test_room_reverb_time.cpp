// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's network rings as long as Sabine says, with the air (scene/room/room_acoustics.hpp): its T30 (ISO 3382-1,
// Schroeder's backward integration, a line fitted from -5 to -35 dB) within 10 % at 125 Hz, 1, 4 and 8 kHz, in every
// test room but the largest live one (16 s: long to play). Ported from GRM Monolith: no band filter (its ringing
// lengthens short decays, its skirts let the neighbouring bands in, Jacobsen & Rindel, J. Sound Vib. 117, 1987); sines
// spread over the octave around the band, Schroeder's phases (IEEE Trans. Inf. Theory 16(1), 1970), excite the modes
// there. An octave, not a third: a decay is a sum of modes that beat, and the fewer modes a band holds, the further its
// T30 strays from the rate every mode shares; over a third of an octave, a dead room's tenth of a second strayed here
// by up to a fifth while every delay's loss met its target within 2 %. Over an octave the room's reverberation time
// changes, so the network is held to the decay Sabine gives these very sines: each stores an energy proportional to its
// reverberation time and loses it at its rate, and both curves are read alike. The two outputs hold the modes with
// uncorrelated weights, two listening places whose decays are averaged as ISO 3382-1 averages its positions. A sudden
// stop would splash every frequency, and the bands that ring longer would outlast the band measured: the sines fade out
// over a raised cosine of 8 of the band's periods, whose spectrum stays near the band, and once they have faded the
// room decays freely.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/tail_network.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_network_design.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double MAX_ERROR = 0.10;
constexpr double FIT_FROM_DB = -5.0;
constexpr double FIT_TO_DB = -35.0;
constexpr double LENGTH_IN_REVERB_TIMES = 1.5;
constexpr double LENGTH_MARGIN = 0.2; // s
constexpr std::size_t SINES = 96;
constexpr double SINE_SPREAD_OCTAVES = 1.0;
constexpr double DECAY_DB = 60.0;
constexpr double EXCITATION_SECONDS = 2.0;
constexpr double FADE_PERIODS = 8.0;
constexpr double BANDS[] = {125.0, 1000.0, 4000.0, 8000.0};

std::vector<double> sine_frequencies(double centre)
{
    std::vector<double> frequencies(SINES);
    for (std::size_t k = 0; k < SINES; ++k)
        frequencies[k] = centre * std::pow(2.0, SINE_SPREAD_OCTAVES *
                                                    (static_cast<double>(k) / static_cast<double>(SINES - 1) - 0.5));
    return frequencies;
}

// Schroeder's backward integral of a decay
std::vector<double> integrated(const std::vector<double>& h)
{
    std::vector<double> decay(h.size());
    double tail = 0.0;
    for (std::size_t i = h.size(); i-- > 0;)
    {
        tail += h[i] * h[i];
        decay[i] = tail;
    }
    return decay;
}

// both outputs' free decays after the sines have faded, integrated backwards and summed
std::vector<double> integrated_free_decay(const TailNetwork& network, const std::vector<double>& frequencies,
                                          double centre, std::size_t samples)
{
    std::vector<double> phases(SINES);
    for (std::size_t k = 0; k < SINES; ++k)
        phases[k] = std::numbers::pi * static_cast<double>(k * k) / static_cast<double>(SINES);
    int line_capacity = 0;
    for (const int l : network.line_lengths)
        line_capacity = std::max(line_capacity, l);
    FeedbackDelayNetwork fdn;
    fdn.apply(network);
    fdn.prepare(RATE, line_capacity, network.decay_lengths);
    const auto excitation = static_cast<std::size_t>(EXCITATION_SECONDS * RATE);
    const auto fade = static_cast<std::size_t>(FADE_PERIODS * RATE / centre);
    const std::size_t length = samples;
    std::vector<double> first, second;
    first.reserve(length);
    second.reserve(length);
    for (std::size_t n = 0; n < excitation + fade + length; ++n)
    {
        double x = 0.0;
        if (n < excitation + fade)
        {
            const double faded = n < excitation ? 0.0 : static_cast<double>(n - excitation) / static_cast<double>(fade);
            const double envelope = 0.5 + 0.5 * std::cos(std::numbers::pi * faded);
            for (std::size_t k = 0; k < SINES; ++k)
                x += envelope *
                     std::sin(2.0 * std::numbers::pi * frequencies[k] * static_cast<double>(n) / RATE + phases[k]);
        }
        const FeedbackDelayNetwork::Outputs out = fdn.process(x);
        if (n >= excitation + fade)
        {
            first.push_back(out.first);
            second.push_back(out.second);
        }
    }
    std::vector<double> decay = integrated(first);
    const std::vector<double> other = integrated(second);
    for (std::size_t i = 0; i < decay.size(); ++i)
        decay[i] += other[i];
    return decay;
}

// Sabine's backward integral of the sines' decays: energy proportional to T, falling by e^(-a n) per sample
std::vector<double> sabine_integrated(const RoomAcoustics& acoustics, const std::vector<double>& frequencies,
                                      std::size_t samples)
{
    std::vector<double> decay(samples, 0.0);
    for (const double f : frequencies)
    {
        const double reverb_time = acoustics.reverb_time(f);
        const double rate = DECAY_DB * std::log(10.0) / 10.0 / (reverb_time * RATE);
        const double tail = reverb_time / (1.0 - std::exp(-rate));
        for (std::size_t i = 0; i < samples; ++i)
            decay[i] += tail * std::exp(-rate * static_cast<double>(i));
    }
    return decay;
}

double t30(const std::vector<double>& decay)
{
    double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0, count = 0.0;
    for (std::size_t i = 0; i < decay.size(); ++i)
    {
        const double db = 10.0 * std::log10(decay[i] / decay[0] + 1e-300);
        if (db > FIT_FROM_DB || db < FIT_TO_DB)
            continue;
        const double t = static_cast<double>(i) / RATE;
        sx += t;
        sy += db;
        sxx += t * t;
        sxy += t * db;
        count += 1.0;
    }
    // the fitted line's slope is (count sxy - sx sy) / (count sxx - sx^2) dB per second; T30 is -60 dB over it
    const double rise = count * sxy - sx * sy;
    return rise < 0.0 ? -60.0 * (count * sxx - sx * sx) / rise : 0.0;
}
} // namespace

int main()
{
    test::TestReport report("room_reverb_time");
    const AirConditions air;
    for (const test::TestRoom& test_room : test::test_rooms(false))
    {
        const RoomAcoustics acoustics(test_room.room, air);
        const TailNetwork network = TailNetworkDesign::design(acoustics, RATE);
        for (const double band : BANDS)
        {
            const std::vector<double> frequencies = sine_frequencies(band);
            double longest = 0.0;
            for (const double f : frequencies)
                longest = std::max(longest, acoustics.reverb_time(f));
            const auto samples = static_cast<std::size_t>((LENGTH_IN_REVERB_TIMES * longest + LENGTH_MARGIN) * RATE);
            const double sabine = t30(sabine_integrated(acoustics, frequencies, samples));
            const double measured = t30(integrated_free_decay(network, frequencies, band, samples));
            report.expect_near(measured, sabine, MAX_ERROR,
                               test_room.name + ", " + std::to_string(static_cast<int>(band)) +
                                   " Hz: T30 as Sabine with the air");
        }
    }
    return report.finish();
}
