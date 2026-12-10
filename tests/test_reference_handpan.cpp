// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The null test: the studio's hand pan is GRM Hand Pan v0.2.3, bit for bit. For instruments that differ in every
// setting (scale, lap, temperature, instrument, mistuning, stereo width, sample rate), the models are the same to the
// last bit, and so is what they play: strikes at 'D', 'O' and 'P' at every kind of velocity, fingers laid and lifted,
// a roll faster than the fingers' slots, notes the instrument does not have, in one channel and in two.
#include <cstddef>
#include <tuple>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "grm_hand_pan/core/instrument.hpp"
#include "grm_hand_pan/core/offline_renderer.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "kit/offline_renderer.hpp"
#include "support/handpan_comparison.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr double SECONDS = 2.5;

handpan::Settings settings_of(int scale, bool on_lap, double temperature, unsigned seed, double mistuning,
                              double width)
{
    handpan::Settings s;
    s.notes = SCALES[static_cast<std::size_t>(scale)].notes();
    s.on_lap = on_lap;
    s.temperature = temperature;
    s.instrument_seed = seed;
    s.mistuning_amount = mistuning;
    s.stereo_width = width;
    return s;
}

// what a player does on these notes: every place, every kind of velocity, fingers laid and lifted, a fast roll
std::vector<TimedTouch> performance(const std::vector<int>& notes)
{
    const TouchPoint d{}, o = FieldShapes::octave_antinode(), p = FieldShapes::fifth_antinode();
    const TouchPoint off_centre{-0.3, 0.55};
    std::vector<TimedTouch> touches;
    for (std::size_t i = 0; i < notes.size(); ++i)
        touches.push_back({0.05 * static_cast<double>(i), notes[i], 20 + static_cast<int>(i) * 13, d});
    touches.push_back({0.6, notes[1], 127, o});
    touches.push_back({0.6, notes[2], 90, p}); // two at once
    touches.push_back({0.7, notes[0], 64, o, TouchKind::rest});
    touches.push_back({0.75, notes[0], 100, d}); // struck through the finger
    touches.push_back({0.8, notes[3], 1, off_centre});
    touches.push_back({0.9, 30, 100, d});        // a note the instrument does not have
    touches.push_back({0.95, notes[4], 0, d});   // no velocity
    touches.push_back({1.0, notes[0], 0, d, TouchKind::lift});
    touches.push_back({1.05, notes[5], 64, p, TouchKind::rest});
    for (int k = 0; k < 48; ++k) // a roll on one field, faster than its pulses end
        touches.push_back({1.2 + 0.004 * k, notes[6], 30 + (k * 7) % 97, k % 2 == 0 ? d : o});
    touches.push_back({1.9, notes[5], 0, d, TouchKind::lift});
    touches.push_back({2.0, notes.back(), 110, p});
    return touches;
}

std::vector<grmh::TimedStrike> reference_performance(const std::vector<TimedTouch>& touches)
{
    std::vector<grmh::TimedStrike> strikes;
    for (const TimedTouch& t : touches)
        strikes.push_back({t.time, t.note, t.velocity, {t.point.x, t.point.y},
                           t.kind == TouchKind::strike ? grmh::TouchKind::strike
                           : t.kind == TouchKind::rest ? grmh::TouchKind::rest
                                                       : grmh::TouchKind::lift});
    return strikes;
}

void compare_samples(test::Identical& same, const std::vector<float>& studio, const std::vector<float>& reference)
{
    same.compare(static_cast<int>(studio.size()), static_cast<int>(reference.size()));
    for (std::size_t n = 0; n < studio.size() && n < reference.size(); ++n)
        same.compare(static_cast<double>(studio[n]), static_cast<double>(reference[n]));
}
} // namespace

int main()
{
    test::TestReport report("reference_handpan");
    // (scale, lap, temperature K, instrument, mistuning, stereo width, sample rate)
    const std::vector<std::tuple<int, bool, double, unsigned, double, double, double>> cases{
        {0, false, 293.15, 1, 1.0, 0.6, 48000.0}, // D Kurd as the plugin starts
        {3, true, 303.15, 7, 0.5, 1.0, 44100.0},  // D Hijaz on the lap, warm, another instrument
        {6, false, 283.15, 3, 0.0, 0.0, 96000.0}, // C Aegean in tune, mono
    };

    test::Identical model, mono, stereo;
    for (const auto& [scale, on_lap, temperature, seed, mistuning, width, rate] : cases)
    {
        const handpan::Settings settings = settings_of(scale, on_lap, temperature, seed, mistuning, width);
        const HandpanModel studio = HandpanInstrument::solve(settings, rate);
        const grmh::Model reference = grmh::solve_instrument(test::reference_settings_of(settings), rate);
        test::compare_fields(model, studio, reference);
        test::compare_sound(model, studio.sound(), reference.sound());

        const std::vector<TimedTouch> touches = performance(settings.notes);
        for (const int channels : {1, 2})
        {
            HandpanEngine engine(channels == 1 ? EngineOutput::mono : EngineOutput::stereo);
            engine.set_model(&studio.sound());
            const AudioBuffer out = OfflineRenderer::render(engine, touches, channels, rate, SECONDS);
            if (channels == 1)
                compare_samples(mono, out.channels[0],
                                grmh::OfflineRenderer::render(reference.sound(), reference_performance(touches),
                                                              SECONDS));
            else
            {
                const auto reference_out = grmh::OfflineRenderer::render_stereo(
                    reference.sound(), reference_performance(touches), SECONDS);
                compare_samples(stereo, out.channels[0], reference_out[0]);
                compare_samples(stereo, out.channels[1], reference_out[1]);
            }
        }
    }
    model.expect(report, "the tone fields, the cavity and the sound model of every instrument");
    mono.expect(report, "every sample of a performance, in one channel");
    stereo.expect(report, "every sample of a performance, in two channels");
    return report.finish();
}
