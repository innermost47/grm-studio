// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The strike the calibrations listen to: one note at the reference velocity, at 'D', rendered in one channel by the
// real-time engine as a host would drive it.
#pragma once

#include <utility>
#include <vector>

#include "constants/finger.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "kit/offline_renderer.hpp"
#include "models/audio_buffer.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/handpan/timed_touch.hpp"

namespace grms::handpan
{
class CalibrationStrike
{
public:
    // `seconds` of `note` struck on `sound`, the pressure as one hears it
    static std::vector<float> render(const SoundModel& sound, int note, double seconds)
    {
        HandpanEngine engine(EngineOutput::mono);
        engine.set_model(&sound);
        AudioBuffer out = OfflineRenderer::render<TimedTouch>(
            engine, {{0.0, note, finger::MIDI_VELOCITY_REFERENCE}}, 1, sound.sample_rate, seconds);
        return std::move(out.channels[0]);
    }

    // the energy of a rendering: the sum of its squared samples
    static double energy(const std::vector<float>& samples)
    {
        double sum = 0.0;
        for (const float s : samples)
            sum = sum + static_cast<double>(s) * s;
        return sum;
    }
};
} // namespace grms::handpan
