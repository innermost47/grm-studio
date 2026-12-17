// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's bore as the air of the room meets it (instruments/didgeridoo/bore_resonances.hpp). A cylinder's
// modes have the modal mass of its column's standing wave, rho S L / 2 (L with its end correction); with no loss at
// its walls, that mass and the open end's radiation resistance [F06] Eq. (6) give each mode the very decay the bore's
// model has, as long as the open end is small against the wavelength (ka < 1/2). On every bore a composer may choose
// (the calibration bore smooth and eaten, a 2 m bass eaten), no mode loses more to the room's air than it decays in all
// while its open end is compact (ka < 1), the air's share growing with the frequency; above, the room's sympathy holds
// its area (session/sympathy/air_sympathy.hpp). A mode driven at the open end has the flow it
// was given there, and sounds with no one blowing. Two didgeridoos of one bore 1.2 m apart in the room's air: the one
// at rest sings with the one that drones, and is silent without the air between them.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <memory>
#include <numbers>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "instruments/didgeridoo/bore_resonances.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "models/air_conditions.hpp"
#include "models/bore_profile.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/bore_request.hpp"
#include "models/didgeridoo/bore_wall.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/didgeridoo/playing.hpp"
#include "models/instrument_placement.hpp"
#include "models/resonance.hpp"
#include "models/sympathy_design.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/radiation/open_end_radiation.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"
#include "session/instrument_voice.hpp"
#include "session/sympathy/air_sympathy.hpp"
#include "session/voices/didgeridoo_voice.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr double MASS_TOLERANCE = 0.03;  // of rho S L / 2: the radiation's load and the end correction's reading
constexpr double DECAY_TOLERANCE = 0.01; // of a lossless cylinder's decay, the open end compact

const double DENSITY = AirDensity::of(AirConditions{});
const double SPEED = SoundSpeed::of(AirConditions{});

// what a mode loses to the air alone, as a monopole of its flow (1/s)
double drained(const Resonance& r)
{
    const double w = r.angular_frequency;
    return DENSITY * w * w * r.radiating_area * r.radiating_area / (8.0 * std::numbers::pi * SPEED * r.modal_mass);
}

// ka of an open end of `area` at the frequency of `r`
double ka(const Resonance& r, double area)
{
    return r.angular_frequency / SPEED * std::sqrt(area / std::numbers::pi);
}

DidgeridooModel model_of(const BoreProfile& profile)
{
    const double end = profile.segments.back().exit_diameter;
    DidgeridooModel model{BoreModes::of(BoreImpedance(profile), BAND_LOW, BAND_HIGH), 0.0,
                          std::numbers::pi * end * end / 4.0};
    for (const BoreSegment& segment : profile.segments)
        model.length += segment.length;
    return model;
}

void check_cylinder(test::TestReport& report)
{
    const double length = 1.3, diameter = 0.040;
    const DidgeridooModel model = model_of({{{length, diameter, diameter}}, 0.0});
    const std::vector<Resonance> modes = BoreResonances::of(model);
    const double effective = length + air_columns::END_CORRECTION * diameter;
    const double expected = DENSITY * model.end_area * effective / 2.0;
    double worst = 0.0;
    for (std::size_t n = 0; n < 5 && n < modes.size(); ++n)
        worst = std::max(worst, std::fabs(modes[n].modal_mass / expected - 1.0));
    const bool at_end = !modes.empty() && modes.front().point == std::size_t{DidgeridooLayout::OPEN_END};
    report.expect(modes.size() >= 5 && worst < MASS_TOLERANCE && at_end,
                  "a lossless cylinder's first five modes: the modal mass of its standing wave, rho S L / 2, at its "
                  "open end (worst " + std::to_string(100.0 * worst) + " %)");

    // the energy at the open end: what its radiation resistance takes is the whole decay of a lossless column
    double furthest = 0.0;
    std::size_t compact = 0;
    for (const Resonance& r : modes)
        if (ka(r, model.end_area) < 0.5)
        {
            const double mass = r.modal_mass / (r.radiating_area * r.radiating_area);
            const double radiated = OpenEndRadiation::of(r.angular_frequency, diameter).real() / (2.0 * mass);
            furthest = std::max(furthest, std::fabs(radiated / r.decay_rate - 1.0));
            ++compact;
        }
    report.expect(compact >= 3 && furthest < DECAY_TOLERANCE,
                  "with no loss at its walls, the mass and the open end's radiation give each mode its decay, the "
                  "open end compact (" + std::to_string(compact) + " modes, worst " + std::to_string(100.0 * furthest) +
                      " %)");
}

void check_bores(test::TestReport& report)
{
    struct Bore
    {
        const char* name;
        BoreRequest request;
    };
    const BoreDesign bass{2.0, 0.045, 0.110, 0.7}; // flaring over its last 60 cm
    const std::vector<Bore> bores{{"calibration", {}},
                                  {"calibration eaten", {BoreDesign{}, BoreWall::termite, 1, {}}},
                                  {"2 m bass eaten", {bass, BoreWall::termite, 2, {}}}};
    for (const Bore& bore : bores)
    {
        DidgeridooVoice voice(RATE, AirConditions{});
        voice.request(bore.request);
        voice.wait_idle();
        const std::vector<Resonance> modes = voice.resonances();
        bool within = !modes.empty();
        double low = 1.0, high = 0.0;
        for (const Resonance& r : modes)
            if (ka(r, voice.model()->end_area) < 1.0)
            {
                within = within && drained(r) < r.decay_rate;
                low = std::min(low, drained(r) / r.decay_rate);
                high = std::max(high, drained(r) / r.decay_rate);
            }
        report.expect(within && modes.size() == voice.model()->bore.input.poles.size() && low < high,
                      std::string(bore.name) + ": no mode loses more to the air than it decays in all while its "
                      "open end is compact, the air's share from " + std::to_string(100.0 * low) + " % to " +
                      std::to_string(100.0 * high) + " %");
    }
}

// one block of `voice` at its open end
std::vector<float> block_of(InstrumentVoice& voice)
{
    std::vector<float> open_end(BLOCK), nose(BLOCK);
    float* points[] = {open_end.data(), nose.data()};
    voice.render(points, BLOCK);
    return open_end;
}

float loudest(const std::vector<float>& samples)
{
    float peak = 0.0f;
    for (const float s : samples)
        peak = std::max(peak, std::fabs(s));
    return peak;
}

void check_driven(test::TestReport& report)
{
    DidgeridooVoice voice(RATE, AirConditions{});
    voice.request({});
    voice.wait_idle();
    voice.update();
    const float before = loudest(block_of(voice));
    const std::complex<double> given{1e-3, -2e-3};
    voice.excite(0, given);
    const bool kept = std::abs(voice.resonance(0) - given) <= 1e-12 * std::abs(given);
    const float after = loudest(block_of(voice));
    report.expect(before == 0.0f && kept && after > 0.0f,
                  "a mode driven at the open end has the velocity it was given there, and sounds with no one blowing");
}

void check_two(test::TestReport& report)
{
    // the first drones, the second at rest, 1.2 m apart, both facing +x, their open ends level
    auto played = [](bool coupled) {
        DidgeridooVoice droning(RATE, AirConditions{}), resting(RATE, AirConditions{});
        droning.request({});
        resting.request({});
        droning.wait_idle();
        resting.wait_idle();
        droning.update();
        resting.update();
        Playing blowing;
        blowing.pressure = SOLVED_LIPS.lung_pressure;
        blowing.tongue = 0.5;
        droning.engine().play(blowing);
        const std::vector<InstrumentPlacement> placed{{Pose{{1.0, 2.0, 1.1}}, droning.points()},
                                                      {Pose{{1.0, 3.2, 1.1}}, resting.points()}};
        const std::vector<std::vector<Resonance>> modes{droning.resonances(), resting.resonances()};
        const SympathyDesign design = AirSympathy::design(placed, modes, DENSITY, SPEED, BLOCK / RATE);
        InstrumentVoice* const voices[] = {&droning, &resting};
        float sung = 0.0f;
        for (int b = 0; b < static_cast<int>(RATE / BLOCK); ++b)
        {
            block_of(droning);
            sung = std::max(sung, loudest(block_of(resting)));
            if (coupled)
                AirSympathy::exchange(design, std::span<InstrumentVoice* const>(voices), BLOCK / RATE);
        }
        return std::pair{sung, design.couplings.size()};
    };
    const auto [sung, pairs] = played(true);
    const auto [alone, none] = played(false);
    report.expect(pairs > 0 && sung > 0.0f && alone == 0.0f,
                  "two didgeridoos of one bore 1.2 m apart: the one at rest sings with the drone (" +
                      std::to_string(pairs) + " pairs of modes, " + std::to_string(sung) +
                      " Pa at its open end), silent without the air between them");
    (void)none;
}
} // namespace

int main()
{
    test::TestReport report("bore_resonances");
    check_cylinder(report);
    check_bores(report);
    check_driven(report);
    check_two(report);
    return report.finish();
}
