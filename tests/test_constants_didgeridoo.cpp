// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's constants agree with the measurements they come from: the declared spreads cover the published
// ranges, and the values of the models of [F06] lie within what was measured on real instruments and players.
#include <numbers>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "constants/didgeridoo/vocal_tract.hpp"
#include "models/air_conditions.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double ROUNDING = 0.01; // the spreads are written with two digits

void check_spreads(test::TestReport& report)
{
    report.expect_near(LENGTH.low(), 1.2, ROUNDING, "the length's spread reaches 1.2 m [T06]");
    report.expect_near(LENGTH.high(), 1.5, ROUNDING, "the length's spread reaches 1.5 m [T06]");
    report.expect_near(MOUTH_DIAMETER.low(), 0.030, ROUNDING, "the mouth end's spread reaches 30 mm [T06]");
    report.expect_near(MOUTH_DIAMETER.high(), 0.050, ROUNDING, "the mouth end's spread reaches 50 mm [T06]");
    for (const MeasuredRange& range :
         {MOUTH_DIAMETERS, FAR_END_DIAMETERS, FIRST_RESONANCES, CHARACTERISTIC_IMPEDANCES, FIRST_PEAKS,
          FIRST_PEAK_RATIOS, FIRST_QUALITY_FACTORS, SECOND_TO_FIRST, HARMONICITIES, PEAK_DECAYS, TRACT_PEAKS,
          PEAK_OPEN_AREAS, DRONES, MOUTH_PRESSURES, FLOWS, TOOTS, MOUTH_LEVELS, MALE_PHONATION,
          NASAL_VALVE_AREAS, FLARE_RATIOS, PVC_DIAMETERS})
        report.expect(range.low > 0.0 && range.low < range.high, "a published range runs from low to high");
}

void check_bore(test::TestReport& report)
{
    report.expect(FLARE_RATIOS.low == 1.0 && FAR_END_DIAMETERS.high / MOUTH_DIAMETERS.low > FLARE_RATIOS.high,
                  "a measured instrument never narrows, nor flares as far as its widest ends allow [S07]");
    report.expect(PVC_DIAMETERS.high == WIDEST_SEALED_MOUTH, "the widest PVC pipe played is the widest sealed [SP08]");
    report.expect(MOUTH_DIAMETERS.holds(MOUTH_DIAMETER.value), "the retained mouth end was measured [S07]");
    report.expect(WIDEST_SEALED_MOUTH <= MOUTH_DIAMETERS.high, "a sealed mouth end within the 38 instruments");
    report.expect(FIRST_RESONANCES.holds(USUAL_DRONE), "the usual drone is a measured first resonance");
    report.expect(FIRST_RESONANCES.holds(DRONES.low) && FIRST_RESONANCES.holds(DRONES.high),
                  "every usual drone is a measured first resonance");
    report.expect(CHARACTERISTIC_IMPEDANCES.high * FIRST_PEAK_RATIOS.low <= FIRST_PEAKS.high,
                  "the first peaks agree with Z0 and Z1 / Z0 [S07]");
    report.expect(BEST_HIGH_IMPEDANCE < WORST_HIGH_IMPEDANCE, "the best instruments are the low ones in 1-2 kHz");
    report.expect(air_columns::SMOOTH_WALL_LOSS < ROUGH_WALL_LOSS, "a rough bore loses more than a smooth one [F06]");

    // a cylinder's characteristic impedance is 4 rho c / (pi d^2): its slope against d^-2, "around 500" [S07],
    // and its far end's resistance rho c / A2, "500 / d2^2" [F06] Eq. (6)
    const AirConditions air{};
    const double rho_c = AirDensity::of(air) * SoundSpeed::of(air);
    report.expect_near(4.0 * rho_c / std::numbers::pi, CYLINDER_CHARACTERISTIC_SLOPE, 0.1,
                       "a cylinder's Z0 against d^-2, around 500 MPa s m^-5 [S07]");
    report.expect_near(4.0 * rho_c / std::numbers::pi, air_columns::RADIATION_HIGH, 0.1,
                       "the far end's resistance at high frequency, 500 / d2^2 [F06]");
    report.expect(CHARACTERISTIC_SLOPE.high() < CYLINDER_CHARACTERISTIC_SLOPE,
                  "real bores flare: their Z0 falls slower than a cylinder's [S07]");
}

void check_models(test::TestReport& report)
{
    // [F06] Table I against what [T06] measured
    report.expect(LENGTH.low() <= 1.3 && 1.3 <= LENGTH.high(), "Table I's length is a measured one");
    report.expect(QUALITY_BAND_LOW <= MODEL_TRACT_MINIMA[0] && MODEL_TRACT_MINIMA[1] <= 3000.0,
                  "Table I's tract minima lie where formants are measured, 1-3 kHz [T06]");
    report.expect(TRACT_PEAKS.holds(HIGH_TONGUE_FIRST_PEAK.value), "the first high-tongue peak is a measured height");
    report.expect(TRACT_PEAKS.holds(MODEL_TRACT_IMPEDANCE), "Table I's tract impedance is a measured peak height");
    report.expect(MOUTH_PRESSURES.holds(MODEL_MOUTH_PRESSURE), "Table I's blowing pressure was measured");
    report.expect(MODEL_STEADY_AREA < PEAK_OPEN_AREAS.low, "the steady lip area lies below the measured peaks");
    report.expect(HIGH_TONGUE_PEAKS[0] < HIGH_DRONE_FORMANT && HIGH_DRONE_FORMANT < HIGH_TONGUE_PEAKS[1],
                  "the high drone's formant lies between two tract peaks [T05]");
    report.expect(LOW_TONGUE_LEVEL < TRACT_PEAKS.low, "the low tongue has no strong peak [T06]");
    report.expect(TRACHEA_DIAMETER * TRACHEA_DIAMETER * std::numbers::pi / 4.0 > GLOTTAL_AREA,
                  "the adducted glottis is narrower than the trachea [F06]");
    report.expect(PLAYING_ABOVE_RESONANCE - 1.0 < PLAYING_RANGE && NOMINAL_ABOVE_RESONANCE - 1.0 < PLAYING_RANGE,
                  "the drone above its resonance, within the lips' range [F06] [S07]");
    report.expect(OPEN_FRACTION > 0.0 && OPEN_FRACTION < 1.0, "the lips open for part of the cycle");
    report.expect(TOOTS.low < SECOND_TO_FIRST.high && SECOND_TO_FIRST.low < TOOTS.high,
                  "toots fall on the measured second resonances [F06] [S07]");
    report.expect_near(SUNG_EXAMPLE_VOICE / SUNG_EXAMPLE_DRONE, 1.5, 0.01, "the sung example is a fifth [W24]");
    report.expect(MALE_PHONATION.holds(SUNG_EXAMPLE_VOICE), "the sung example within a man's phonation [HDP71]");
    report.expect_near(12.0 * std::log2(MALE_PHONATION.high / MALE_PHONATION.low), 38.0, 0.01,
                       "a man's phonation spans 38 semitones [HDP71]");
    report.expect(MALE_PHONATION.low > DRONES.low, "the drone lies below a man's singing [W24]");
}
} // namespace

int main()
{
    test::TestReport report("constants_didgeridoo");
    check_spreads(report);
    check_bore(report);
    check_models(report);
    return report.finish();
}
