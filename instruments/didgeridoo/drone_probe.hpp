// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A steady drone played and measured as [T06] measured players: the loop (instruments/didgeridoo/didgeridoo_loop.hpp)
// blown at a constant pressure, the tongue held, left to settle, then what the lips did over half a second
// (instruments/didgeridoo/lip_motion_meter.hpp).
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_loop.hpp"
#include "instruments/didgeridoo/lip_motion_meter.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "models/bore_response.hpp"
#include "models/didgeridoo/lip_calibration.hpp"
#include "models/didgeridoo/lip_motion.hpp"

namespace grms::didgeridoo
{
class DroneProbe
{
public:
    static constexpr double SETTLE = 1.0;  // s, the drone's onset left out
    static constexpr double MEASURE = 0.5; // s, about 35 cycles

    static LipMotion of(const BoreResponse& bore, const TongueModes& tongues, const LipCalibration& calibration,
                        double tongue, double sample_rate, AirFlow air_flow = AirFlow::turbulent)
    {
        DidgeridooLoop loop(bore, tongues, calibration, sample_rate, {}, air_flow);
        Playing playing;
        playing.pressure = calibration.lung_pressure;
        playing.tongue = tongue;
        loop.play(playing);
        const auto settle = static_cast<int>(std::lround(SETTLE * sample_rate));
        const auto measure = static_cast<std::size_t>(std::lround(MEASURE * sample_rate));
        for (int i = 0; i < settle; ++i)
            loop.step();
        std::vector<double> opening(measure), flow(measure), mouth(measure);
        for (std::size_t i = 0; i < measure; ++i)
        {
            loop.step();
            opening[i] = loop.opening();
            flow[i] = loop.flow();
            mouth[i] = loop.mouth_pressure();
        }
        return LipMotionMeter::of(opening, flow, mouth, sample_rate);
    }
};
} // namespace grms::didgeridoo
