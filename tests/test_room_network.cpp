// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's network, as GRM Monolith's tests hold it: its order reaches 0.15 T60 fs [SL61] in every test room and in
// the most reverberant room it may become, its decay all-passes within the memory prepared for them (coloration); its
// echoes are dense from 100 to 300 ms, Abel & Huang's normalised echo density at 0.75 at least (J. S. Abel, P. Huang,
// "A simple, robust measure of reverberation echo density", AES 121st Conv., 2006); it is linear: a loud input comes
// out as a soft one, scaled, to rounding; its two outputs are uncorrelated and carry the same energy [MF09].
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

#include "constants/room_tail.hpp"
#include "models/air_conditions.hpp"
#include "models/room_face.hpp"
#include "models/tail_network.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "scene/room/room_acoustics.hpp"
#include "scene/room/tail_delays.hpp"
#include "scene/room/tail_network_design.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double DENSITY_WINDOW = 0.02; // s, Abel & Huang's sliding window
constexpr double DENSITY_FROM = 0.1;    // s
constexpr double DENSITY_TO = 0.3;      // s
constexpr double MIN_DENSITY = 0.75;    // Monolith, 08/12/2026: lowest 0.83-0.92 in every room size
constexpr double LINEARITY_SECONDS = 1.0;
constexpr double SOFT_SCALE = 1e-4;
constexpr double MAX_RESIDUAL_DB = -100.0;
constexpr double MAX_OUTPUT_CORRELATION = 0.1;
constexpr double MAX_OUTPUT_IMBALANCE_DB = 0.5;

FeedbackDelayNetwork network_of(const TailNetwork& design, const TailDelays::Capacities& capacities)
{
    FeedbackDelayNetwork fdn;
    fdn.apply(design);
    fdn.prepare(RATE, capacities.line, capacities.decays);
    return fdn;
}

std::vector<FeedbackDelayNetwork::Outputs> play(FeedbackDelayNetwork fdn, const std::vector<double>& input)
{
    std::vector<FeedbackDelayNetwork::Outputs> out;
    out.reserve(input.size());
    for (const double x : input)
        out.push_back(fdn.process(x));
    return out;
}

// the share of samples beyond one standard deviation (Hann-weighted), over a Gaussian's, erfc(1 / sqrt 2)
double echo_density(const std::vector<FeedbackDelayNetwork::Outputs>& h, std::size_t centre, std::size_t half)
{
    std::vector<double> w(2 * half + 1);
    double weights = 0.0, energy = 0.0;
    for (std::size_t k = 0; k < w.size(); ++k)
    {
        const double offset = static_cast<double>(k) - static_cast<double>(half);
        w[k] = 0.5 * (1.0 + std::cos(std::numbers::pi * offset / static_cast<double>(half + 1)));
        weights += w[k];
    }
    for (std::size_t k = 0; k < w.size(); ++k)
    {
        const double x = h[centre + k - half].first;
        energy += w[k] / weights * x * x;
    }
    const double sigma = std::sqrt(energy);
    double beyond = 0.0;
    for (std::size_t k = 0; k < w.size(); ++k)
        if (std::fabs(h[centre + k - half].first) > sigma)
            beyond += w[k] / weights;
    return beyond / std::erfc(1.0 / std::numbers::sqrt2);
}
} // namespace

int main()
{
    test::TestReport report("room_network");
    const AirConditions air;
    const TailDelays::Capacities capacities = TailDelays::capacities(RATE, air);

    // coloration: enough modes, in the memory prepared
    std::vector<test::TestRoom> rooms = test::test_rooms(true);
    ShoeboxRoom tiled;
    tiled.size = room_tail::LARGEST_ROOM;
    tiled.faces.fill(SurfaceMaterialId::ceramic_tiles); // 0.01 to 0.02: the least absorbing
    rooms.push_back({"largest tiled room", tiled});
    for (const test::TestRoom& test_room : rooms)
    {
        const RoomAcoustics acoustics(test_room.room, air);
        const TailNetwork network = TailNetworkDesign::design(acoustics, RATE);
        const double required = TailDelays::required_order(TailDelays::longest_reverb_time(acoustics), RATE);
        double order = 0.0;
        bool fits = true;
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            order += network.line_lengths[i] + network.decay_lengths[i];
            fits = fits && network.decay_lengths[i] <= capacities.decays[i] &&
                   network.line_lengths[i] <= capacities.line;
        }
        report.expect(order >= required && fits, test_room.name + ": order " + std::to_string(order) + " for " +
                                                     std::to_string(required) + " required, within its memory");
    }

    for (const Vector3& size : test::TEST_ROOM_SIZES)
    {
        const std::string name = test::name_of(size, RoomFinish::studio);
        const ShoeboxRoom room = RoomFinishes::finished(size, RoomFinish::studio);
        const RoomAcoustics acoustics(room, air);
        const TailNetwork design = TailNetworkDesign::design(acoustics, RATE);

        // echo density
        std::vector<double> impulse(static_cast<std::size_t>((DENSITY_TO + DENSITY_WINDOW) * RATE), 0.0);
        impulse[0] = 1.0;
        const auto h = play(network_of(design, capacities), impulse);
        const auto half = static_cast<std::size_t>(DENSITY_WINDOW * RATE / 2.0);
        double lowest = 1e9;
        for (auto c = static_cast<std::size_t>(DENSITY_FROM * RATE); c < static_cast<std::size_t>(DENSITY_TO * RATE);
             c += half)
            lowest = std::min(lowest, echo_density(h, c, half));
        report.expect(lowest >= MIN_DENSITY, name + ": echoes dense from 100 to 300 ms (lowest normalised "
                                                    "density " + std::to_string(lowest) + ")");

        // linearity, and two uncorrelated outputs of the same energy
        const std::vector<double> noise =
            test::noise(static_cast<std::size_t>(LINEARITY_SECONDS * RATE), 7);
        std::vector<double> soft(noise.size());
        std::ranges::transform(noise, soft.begin(), [](double x) { return x * SOFT_SCALE; });
        const auto loud = play(network_of(design, capacities), noise);
        const auto quiet = play(network_of(design, capacities), soft);
        double error = 0.0, energy = 0.0, first = 0.0, second = 0.0, cross = 0.0;
        for (std::size_t n = 0; n < loud.size(); ++n)
        {
            const double a = quiet[n].first / SOFT_SCALE - loud[n].first;
            error += a * a;
            energy += loud[n].first * loud[n].first;
            first += loud[n].first * loud[n].first;
            second += loud[n].second * loud[n].second;
            cross += loud[n].first * loud[n].second;
        }
        const double residual = 10.0 * std::log10(error / energy + 1e-300);
        report.expect(residual < MAX_RESIDUAL_DB,
                      name + ": linear, a soft input comes out scaled (residual " + std::to_string(residual) + " dB)");
        const double correlation = cross / std::sqrt(first * second);
        const double imbalance = 10.0 * std::log10(first / second);
        report.expect(std::fabs(correlation) < MAX_OUTPUT_CORRELATION &&
                          std::fabs(imbalance) < MAX_OUTPUT_IMBALANCE_DB,
                      name + ": its two outputs uncorrelated (" + std::to_string(correlation) +
                          ") and of the same energy (" + std::to_string(imbalance) + " dB)");
    }
    return report.finish();
}
