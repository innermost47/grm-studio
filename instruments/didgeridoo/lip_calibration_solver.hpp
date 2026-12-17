// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The player's lips and breath (models/didgeridoo/lip_calibration.hpp) solved from what [T06], [F06] and [S07] measured
// of players' drones (constants/didgeridoo/lips.hpp, player.hpp): no source gives the lips' mass, stiffness or
// damping, nor the pressure in the lungs behind the tract. They are hidden nodes; a drone played by the loop
// (instruments/didgeridoo/drone_probe.hpp) on the calibration bore says, for each of their values, what the measured
// quantities would be:
//   the drone above the first resonance, 1.03 f1 [F06] Table I, "about 3 Hz above" [T06]: between 1.00 and 1.06;
//   the lips open half the cycle [T06] Fig. 9(b): about 0.5, to half its last digit;
//   their widest opening, 110 to 135 mm2 [T06] Fig. 9(b), tongue high and tongue low;
//   the opening's harmonics falling as 1 / n^2 [F06] Eq. (8): an exponent of about 2;
//   the mean flow, 0.1 to 0.3 L/s, and the pressure in the mouth, 800 to 2000 Pa [T06] Fig. 10;
//   and the lips' quality, from the energy brass players' lips hold and lose each cycle [B20] (constants/didgeridoo/
//   lips.hpp): without it nothing holds the lips' damping, and lossless lips play the drones as well.
// Eight measurements, five unknowns: the network says whether one set of lips plays them all.
#pragma once

#include <cmath>
#include <future>
#include <map>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "grm.hpp"
#include "instruments/didgeridoo/drone_probe.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "kit/network.hpp"
#include "models/bore_response.hpp"
#include "models/didgeridoo/lip_calibration.hpp"
#include "models/didgeridoo/lip_motion.hpp"

namespace grms::didgeridoo
{
// the band the bore is played over, and the rate the drones are played at, when the lips are calibrated
inline constexpr double BAND_LOW = 20.0, BAND_HIGH = 3000.0; // Hz: every measurement of [S07] stops at 3 kHz
inline constexpr double CALIBRATION_RATE = 48000.0;         // Hz

class LipCalibrationSolver
{
public:
    struct Solution
    {
        LipCalibration lips;
        LipMotion high, low; // what they play, tongue high and tongue low
        grm::Result result;
    };

    static Solution solve(const BoreResponse& bore, const TongueModes& tongues, double sample_rate)
    {
        grm::Network net;
        const std::vector<std::string> unknowns{"tuning", "quality", "rest area", "gain", "lung pressure"};
        net.add_node("tuning", START.tuning);
        net.add_node("quality", START.quality);
        net.add_node("rest area", START.rest_area, true);
        net.add_node("gain", START.gain);
        net.add_node("lung pressure", START.lung_pressure);
        const double first = DidgeridooLoop::first_mode(bore);
        const auto lips = [&net, first](const grm::Values& v) {
            return LipCalibration{v[net.index("tuning")], v[net.index("quality")], v[net.index("rest area")],
                                  v[net.index("gain")], v[net.index("lung pressure")], first};
        };
        // each drone played once for a set of values, whichever relation asks
        auto played = std::make_shared<std::map<std::vector<double>, std::pair<LipMotion, LipMotion>>>();
        const auto drones = [=, &bore, &tongues](const grm::Values& v) -> const std::pair<LipMotion, LipMotion>& {
            const LipCalibration c = lips(v);
            const std::vector<double> key{c.tuning, c.quality, c.rest_area, c.gain, c.lung_pressure};
            auto found = played->find(key);
            if (found == played->end())
            {
                // the two tongues at once
                auto tongue_low = std::async(std::launch::async,
                                             [&] { return DroneProbe::of(bore, tongues, c, 0.0, sample_rate, AirFlow::laminar); });
                LipMotion tongue_high = DroneProbe::of(bore, tongues, c, 1.0, sample_rate, AirFlow::laminar);
                found = played->emplace(key, std::pair{tongue_high, tongue_low.get()}).first;
            }
            return found->second;
        };

        std::map<std::string, grm::Measurement> measured;
        // Q = 2 pi E / W, as uncertain as the work measured
        measured["quality"] = {2.0 * std::numbers::pi * LIP_KINETIC_ENERGY / LIP_WORK_PER_CYCLE.value,
                               LIP_WORK_PER_CYCLE.sigma_dex()};
        const auto relate = [&](const std::string& name, double start, grm::Measurement measurement, auto quantity) {
            net.add_node(name, start);
            std::vector<std::string> nodes = unknowns;
            nodes.push_back(name);
            const int node = net.index(name);
            net.add_fn(
                name, nodes,
                [=](const grm::Values& v) {
                    const auto& d = drones(v);
                    const double q = quantity(d);
                    return droning(d.first) && droning(d.second) && q > 0.0 ? std::log10(q) - std::log10(v[node])
                                                                             : FAILED;
                },
                EXACT);
            measured[name] = measurement;
        };
        relate("drone over first resonance", PLAYING_ABOVE_RESONANCE,
               network::between(1.0, 1.0 + PLAYING_RANGE),
               [first](const auto& d) { return d.first.frequency / first; });
        relate("open fraction", OPEN_FRACTION, about(OPEN_FRACTION, HALF_DIGIT),
               [](const auto& d) { return d.first.open_fraction; });
        relate("peak area, tongue high", PEAK_OPEN_AREAS.high,
               network::between(PEAK_OPEN_AREAS.low, PEAK_OPEN_AREAS.high),
               [](const auto& d) { return d.first.peak_area; });
        relate("peak area, tongue low", PEAK_OPEN_AREAS.low,
               network::between(PEAK_OPEN_AREAS.low, PEAK_OPEN_AREAS.high),
               [](const auto& d) { return d.second.peak_area; });
        relate("harmonic exponent", AREA_HARMONIC_EXPONENT, about(AREA_HARMONIC_EXPONENT, HALF_UNIT),
               [](const auto& d) { return -d.first.harmonic_slope; });
        relate("mean flow", std::sqrt(FLOWS.low * FLOWS.high), network::between(FLOWS.low, FLOWS.high),
               [](const auto& d) { return d.first.mean_flow; });
        relate("mouth pressure", std::sqrt(MOUTH_PRESSURES.low * MOUTH_PRESSURES.high),
               network::between(MOUTH_PRESSURES.low, MOUTH_PRESSURES.high),
               [](const auto& d) { return d.first.mouth_pressure; });

        Solution solution{{}, {}, {}, net.solve(measured, SOLVER_STEPS)};
        if (!solution.result.converged)
            throw std::runtime_error("the lips' network did not converge (" +
                                     std::to_string(solution.result.iterations) + " steps, cost " +
                                     std::to_string(solution.result.cost) + ")");
        solution.lips = lips(grm::Values{solution.result.values});
        std::tie(solution.high, solution.low) = drones(grm::Values{solution.result.values});
        return solution;
    }

private:
    static constexpr int SOLVER_STEPS = 100;
    static constexpr double EXACT = 1e-6;     // the sigma of a relation that must hold
    static constexpr double FAILED = 10.0;    // a drone that did not sound: ten decades off
    static constexpr double NEVER_OPEN = 0.05, ALWAYS_OPEN = 0.95; // of each cycle
    static constexpr double HALF_DIGIT = 0.05; // "about 0.5"
    static constexpr double HALF_UNIT = 0.5;   // "about 2"
    // where the hidden nodes start: lips of the measured quality that sound a drone on the calibration bore (a sweep);
    // their bore is the one solved on, its resonance not a node
    static constexpr LipCalibration START{0.8, 6.1, -10.0e-6, 0.002, 2000.0, 0.0};

    // lips that open and close every cycle: a drone, not a steady leak nor silence
    static bool droning(const LipMotion& motion)
    {
        return motion.frequency > 0.0 && motion.open_fraction > NEVER_OPEN && motion.open_fraction < ALWAYS_OPEN;
    }

    // a value given as "about", to `half` either side
    static grm::Measurement about(double value, double half)
    {
        return {value, std::log10(1.0 + half / value)};
    }
};
} // namespace grms::didgeridoo
