// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's loop with the lips the build solved: a modal response played in time is the response; the lips
// stepped exactly ring at their natural frequency and settle where the pressure holds them; on the calibration bore,
// at every sample rate, the drone plays what players' drones measured (frequency, lips closed half the cycle, their
// widest opening, the fall of its harmonics, flow, mouth pressure), turbulent as it is heard; the turbulence breathes
// between the harmonics, only while the lips are open; a voice whose folds never close changes nothing, one sung a
// fifth above brings out the odd multiples of f/2 [W24] Fig. 4.
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "instruments/didgeridoo/drone_probe.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "modules/exciters/lips/lip_valve.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"
#include "modules/resonators/modal_response_player.hpp"
#include "kit/spectrum_probe.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double TWO_PI = 2.0 * std::numbers::pi;
// how far the turbulence lifts the floor between the drone's harmonics at least (dB): a laminar drone has none
constexpr double BREATH_RISE = 20.0;
// a component of the sung drone at 3f/2 relative to the fundamental (dB) at least, and how far above the drone's own
// at that frequency, where an unsung drone has none (thresholds of this test, not measurements)
constexpr double SUNG_COMPONENT = -30.0;
constexpr double SUNG_RISE = 30.0;

// a response played in time answers a sine as the response says, in level and phase
void check_player(test::TestReport& report)
{
    const ModalResponse response{{{-30.0, TWO_PI * 200.0}, {-60.0, TWO_PI * 900.0}},
                                 {{4.0e5, 1.0e5}, {-2.0e5, 3.0e5}},
                                 1.5e4,
                                 2.0};
    const double fs = 48000.0, f = 500.0;
    ModalResponsePlayer player;
    player.prepare(response, fs);
    const int n = static_cast<int>(fs);
    std::complex<double> in{}, out{};
    for (int i = 0; i < 2 * n; ++i)
    {
        const double flow = std::sin(TWO_PI * f * i / fs);
        const double history = player.history(), gain = player.gain();
        const double pressure = player.push(flow);
        if (std::fabs(history + gain * flow - pressure) > 1e-9 * std::fabs(pressure) + 1e-9)
        {
            report.expect(false, "the output is its history plus its gain times the flow");
            return;
        }
        if (i >= n)
        {
            in += flow * std::polar(1.0, -TWO_PI * f * i / fs);
            out += pressure * std::polar(1.0, -TWO_PI * f * i / fs);
        }
    }
    // the flow held over a sample is the sine delayed by half a sample, as heard by the modes
    const std::complex<double> wanted = ResonanceFit::value(response, TWO_PI * f);
    const std::complex<double> got = out / in;
    report.expect(std::abs(got / wanted - 1.0) < 0.02,
                  "a response played in time answers a sine as it says, within 2 %");
}

// the lips, pushed then let go, ring at their natural frequency, their amplitude falling by e^{-pi/Q} each cycle
void check_valve(test::TestReport& report)
{
    const double fs = 48000.0;
    LipValve valve;
    valve.prepare({50.0, 6.0, 0.0, 0.01}, fs);
    for (int i = 0; i < 100; ++i)
        valve.step(1000.0);
    std::vector<double> peaks;
    double last = valve.opening(), before = last;
    for (int i = 0; i < static_cast<int>(fs); ++i)
    {
        valve.step(0.0);
        const double now = valve.opening();
        if (last > before && last > now && last > 0.0)
            peaks.push_back(last);
        before = last;
        last = now;
    }
    const double decay = peaks[2] / peaks[1];
    // a damped oscillator: x ~ e^{-w0 t / 2Q} cos(w_d t), its peaks one damped period apart
    const double w0 = TWO_PI * 50.0, damping = w0 / 12.0, wd = std::sqrt(w0 * w0 - damping * damping);
    report.expect(std::fabs(decay - std::exp(-damping * TWO_PI / wd)) < 1e-3,
                  "the lips let go ring as a damped oscillator of their natural frequency and quality");
    LipValve held;
    held.prepare({50.0, 6.0, -1.0e-6, 0.01}, fs);
    for (int i = 0; i < static_cast<int>(fs); ++i)
        held.step(1000.0);
    report.expect(std::fabs(held.opening() - (-1.0e-6 + 0.01 * 1000.0 / (w0 * w0))) < 1e-9,
                  "under a steady pressure the lips settle at S0 + K p / w0^2");
}

void check_drone(test::TestReport& report)
{
    const BoreImpedance bore({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS});
    const BoreResponse response = BoreModes::of(bore, BAND_LOW, BAND_HIGH);
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    const double first = DidgeridooLoop::first_mode(response);
    std::printf("  lips: tuning %.3f, Q %.2f, rest %.1f mm2, gain %.4g m2/(Pa s2), lungs %.0f Pa\n",
                SOLVED_LIPS.tuning, SOLVED_LIPS.quality, SOLVED_LIPS.rest_area * 1e6, SOLVED_LIPS.gain,
                SOLVED_LIPS.lung_pressure);
    for (const double fs : test::SAMPLE_RATES)
    {
        const std::string at = " at " + std::to_string(static_cast<int>(fs)) + " Hz";
        for (const double tongue : {1.0, 0.0})
        {
            const LipMotion m = DroneProbe::of(response, tongues, SOLVED_LIPS, tongue, fs);
            const std::string where = (tongue > 0.5 ? " (tongue high" : " (tongue low") + at + ")";
            std::printf("  %s: f %.2f Hz (%.3f f1), open %.3f, peak %.1f mm2, slope %.2f, flow %.3f L/s, "
                        "mouth %.0f Pa\n",
                        where.c_str(), m.frequency, m.frequency / first, m.open_fraction, m.peak_area * 1e6,
                        m.harmonic_slope, m.mean_flow * 1e3, m.mouth_pressure);
            const double above = m.frequency / first;
            report.expect(above > 1.0 && above < 1.0 + PLAYING_RANGE, "a drone a little above f1" + where);
            report.expect(std::fabs(m.open_fraction - OPEN_FRACTION) < 0.1, "the lips open half the cycle" + where);
            report.expect(m.peak_area > 0.9 * PEAK_OPEN_AREAS.low && m.peak_area < 1.1 * PEAK_OPEN_AREAS.high,
                          "their widest opening a measured one" + where);
            report.expect(std::fabs(-m.harmonic_slope - AREA_HARMONIC_EXPONENT) < 0.5,
                          "the opening's harmonics fall as 1/n^2" + where);
            report.expect(m.mean_flow > 0.9 * FLOWS.low && m.mean_flow < 1.1 * FLOWS.high,
                          "a flow players blow" + where);
            report.expect(m.mouth_pressure > MOUTH_PRESSURES.low && m.mouth_pressure < MOUTH_PRESSURES.high,
                          "a pressure players hold in the mouth" + where);
        }
    }
}
// the noise floor between the harmonics, 4 to 8 kHz, of a drone a second long after a second of onset
double breath_floor(const BoreResponse& response, const TongueModes& tongues, AirFlow air_flow, bool& closed_silent)
{
    constexpr double FS = 48000.0;
    DidgeridooLoop loop(response, tongues, SOLVED_LIPS, FS, {}, air_flow);
    Playing playing;
    playing.pressure = SOLVED_LIPS.lung_pressure;
    loop.play(playing);
    std::vector<float> heard;
    closed_silent = true;
    for (int i = 0; i < 2 * static_cast<int>(FS); ++i)
    {
        const double area = loop.area(); // the opening this sample's flow goes through
        const double acceleration = loop.step();
        closed_silent = closed_silent && (area > 0.0 || loop.noise_pressure() == 0.0);
        if (i >= static_cast<int>(FS))
            heard.push_back(static_cast<float>(acceleration));
    }
    return SpectrumProbe(heard, FS).floor(4000.0, 8000.0, 0.0, 1.0);
}

void check_breath(test::TestReport& report)
{
    const BoreImpedance bore({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS});
    const BoreResponse response = BoreModes::of(bore, BAND_LOW, BAND_HIGH);
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    bool laminar_silent = false, turbulent_silent = false;
    const double laminar = breath_floor(response, tongues, AirFlow::laminar, laminar_silent);
    const double turbulent = breath_floor(response, tongues, AirFlow::turbulent, turbulent_silent);
    std::printf("  floor between the harmonics, 4-8 kHz: laminar %.1f dB, turbulent %.1f dB\n", laminar, turbulent);
    report.expect(turbulent - laminar > BREATH_RISE, "the turbulence breathes between the harmonics");
    report.expect(turbulent_silent, "no turbulence while the lips are closed");
}
// the drone's level (dB) at `frequency` relative to its fundamental, sung at `voice` Hz with the folds closing
// `depth` of the way, a second after a second of onset; `heard` keeps what was played
double sung_level(const BoreResponse& response, const TongueModes& tongues, double voice, double depth,
                  double frequency, std::vector<float>& heard)
{
    constexpr double FS = 48000.0;
    DidgeridooLoop loop(response, tongues, SOLVED_LIPS, FS);
    Playing playing;
    playing.pressure = SOLVED_LIPS.lung_pressure;
    playing.voice = voice;
    playing.voice_depth = depth;
    loop.play(playing);
    heard.clear();
    for (int i = 0; i < 2 * static_cast<int>(FS); ++i)
    {
        const double acceleration = loop.step();
        if (i >= static_cast<int>(FS))
            heard.push_back(static_cast<float>(acceleration));
    }
    const SpectrumProbe probe(heard, FS);
    const double fundamental = probe.strongest(0.9 * frequency / 1.5, 1.1 * frequency / 1.5, 0.0, 1.0).level;
    return probe.strongest(0.97 * frequency, 1.03 * frequency, 0.0, 1.0).level - fundamental;
}

void check_voice(test::TestReport& report)
{
    const BoreImpedance bore({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS});
    const BoreResponse response = BoreModes::of(bore, BAND_LOW, BAND_HIGH);
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    const double drone = DroneProbe::of(response, tongues, SOLVED_LIPS, 0.0, 48000.0).frequency;
    const double fifth = drone * SUNG_EXAMPLE_VOICE / SUNG_EXAMPLE_DRONE;
    std::vector<float> silent, apart, sung;
    const double without = sung_level(response, tongues, 0.0, 1.0, fifth, silent);
    sung_level(response, tongues, fifth, 0.0, fifth, apart);
    report.expect(apart == silent, "a voice whose folds never close changes nothing");
    const double with = sung_level(response, tongues, fifth, 1.0, fifth, sung);
    std::printf("  at 3f/2 (%.1f Hz): %.1f dB without the voice, %.1f dB sung a fifth above\n", fifth, without,
                with);
    report.expect(with > SUNG_COMPONENT && without < with - SUNG_RISE,
                  "singing a fifth above brings out the multiples of f/2 [W24]");
}
} // namespace

int main()
{
    test::TestReport report("didgeridoo_loop");
    check_player(report);
    check_valve(report);
    check_drone(report);
    check_breath(report);
    check_voice(report);
    return report.finish();
}
