// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The impedance of an air column [F06] section II C: a cylinder is Eq. (3) exactly, a cone cut in pieces is the same
// cone, a truncated cone's maxima are Eq. (1)'s roots, a cylinder resonates at (2n - 1) c / 4 (L + 0.3 d); PVC pipes
// of [SP08] lose impedance as they widen; a flared rough bore lands within what [S07] measured on 38 instruments.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "models/air_conditions.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/impedance_peaks.hpp"
#include "instruments/didgeridoo/bore_signature_meter.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
using Complex = std::complex<double>;
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr double EXACT = 1e-9;
constexpr double GRID = 0.25; // Hz, finer than the sharpest peak [S07] measured (Q 86 at 50 Hz: 0.6 Hz wide)

const double SPEED = SoundSpeed::of(AirConditions{});

// a column of one segment, or of `pieces` equal pieces of the same cone
BoreProfile cone(double length, double entry, double exit, double wall_loss, int pieces = 1)
{
    BoreProfile profile{{}, wall_loss};
    for (int i = 0; i < pieces; ++i)
    {
        const double from = entry + (exit - entry) * i / pieces, to = entry + (exit - entry) * (i + 1) / pieces;
        profile.segments.push_back({length / pieces, from, to});
    }
    return profile;
}

double magnitude_at(const BoreImpedance& bore, double hertz) { return std::abs(bore.input(TWO_PI * hertz)); }

std::vector<ImpedancePeak> peaks_of(const BoreImpedance& bore, double low, double high)
{
    return ImpedancePeaks::maxima([&](double f) { return magnitude_at(bore, f); }, low, high, GRID);
}

void check_cylinder(test::TestReport& report)
{
    // lossless, open end at zero pressure: Z_in = j Z0 tan kL [F06] Eq. (3)
    const double length = 1.2, diameter = 0.038;
    const BoreImpedance bore(cone(length, diameter, diameter, 0.0));
    const double z0 = 4.0 * AirDensity::of(AirConditions{}) * SPEED / (std::numbers::pi * diameter * diameter);
    bool exact = true;
    for (const double hertz : {37.0, 101.0, 333.0, 1234.0, 2999.0})
    {
        const double omega = TWO_PI * hertz;
        const Complex expected{0.0, z0 * std::tan(omega / SPEED * length)};
        const Complex got = BoreImpedance::input(bore.transfer(omega), 0.0);
        exact = exact && std::abs(got - expected) <= EXACT * std::abs(expected);
    }
    report.expect(exact, "a lossless cylinder open at its end is j Z0 tan kL [F06] Eq. (3)");
}

void check_chaining(test::TestReport& report)
{
    // a cone, whole or in thirteen segments, and with pieces half as long: the same impedance
    const BoreImpedance whole(cone(1.3, 0.040, 0.100, ROUGH_WALL_LOSS));
    const BoreImpedance segments(cone(1.3, 0.040, 0.100, ROUGH_WALL_LOSS, 13));
    const BoreImpedance halves(cone(1.3, 0.040, 0.100, ROUGH_WALL_LOSS, static_cast<int>(
                                                                           2.0 * 1.3 / air_columns::LOSS_PIECE)));
    bool same = true, converged = true, reciprocal = true;
    for (const double hertz : {45.0, 70.0, 210.0, 1500.0, 2900.0})
    {
        const double omega = TWO_PI * hertz;
        const TwoPort t = whole.transfer(omega);
        same = same && std::abs(segments.input(omega) / whole.input(omega) - 1.0) < 1e-3;
        converged = converged && std::abs(halves.input(omega) / whole.input(omega) - 1.0) < 1e-3;
        reciprocal = reciprocal && std::abs(t.a * t.d - t.b * t.c - 1.0) < EXACT;
    }
    report.expect(same, "a cone cut in thirteen segments is the same cone");
    report.expect(converged, "pieces half as long change its impedance by less than 0.1 %");
    report.expect(reciprocal, "a cone is reciprocal: ad - bc = 1");
}

// the n-th root of Eq. (1), k L' = n pi - arctan(k d1 L' / (d2 - d1)), by bisection
double equation_one(int n, double effective, double d1, double d2)
{
    const auto residual = [&](double k) {
        return k * effective - n * std::numbers::pi + std::atan(k * d1 * effective / (d2 - d1));
    };
    double low = (n - 1) * std::numbers::pi / effective, high = n * std::numbers::pi / effective;
    for (int i = 0; i < 200; ++i)
    {
        const double middle = 0.5 * (low + high);
        (residual(middle) < 0.0 ? low : high) = middle;
    }
    return 0.5 * (low + high) * SPEED / TWO_PI;
}

// the n-th zero of d(w) of a lossless column open at its end: where its input impedance is infinite
double infinite_impedance(const BoreImpedance& bore, double low, double high)
{
    const auto d = [&](double hertz) { return bore.transfer(TWO_PI * hertz).d.real(); };
    for (int i = 0; i < 200; ++i)
    {
        const double middle = 0.5 * (low + high);
        (d(middle) * d(low) > 0.0 ? low : high) = middle;
    }
    return 0.5 * (low + high);
}

void check_truncated_cone(test::TestReport& report)
{
    const double effective = 1.3, d1 = 0.040, d2 = 0.100;
    const BoreImpedance bore(cone(effective, d1, d2, 0.0));
    for (int n = 1; n <= 5; ++n)
    {
        const double root = equation_one(n, effective, d1, d2);
        const double zero = infinite_impedance(bore, root * 0.9, root * 1.1);
        report.expect_near(zero, root, EXACT, "a truncated cone's maximum " + std::to_string(n) + " is Eq. (1)'s root");
        // [F06] Eq. (2), "approximately"
        const double m = n - 0.5;
        const double approximate = m * SPEED / (4.0 * effective) *
                                   (1.0 + std::sqrt(1.0 + 4.0 * (d2 - d1) / (std::numbers::pi * std::numbers::pi *
                                                                             d1 * m * m)));
        std::printf("  cone mode %d: Eq. (1) %.2f Hz, Eq. (2) %.2f Hz\n", n, root, approximate);
    }
}

void check_radiating_cylinder(test::TestReport& report)
{
    // [F06] Table I: 1.3 m, 40 mm, beta = 12
    const double length = 1.3, diameter = 0.040;
    const BoreImpedance bore(cone(length, diameter, diameter, ROUGH_WALL_LOSS));
    const auto peaks = peaks_of(bore, 20.0, 1000.0);
    const double first = SPEED / (4.0 * (length + air_columns::END_CORRECTION * diameter));
    report.expect_near(peaks.front().frequency, first, 0.01, "a cylinder resonates at c / 4 (L + 0.3 d) [F06]");
    for (std::size_t n = 1; n < 5 && n < peaks.size(); ++n)
        report.expect_near(peaks[n].frequency / peaks.front().frequency, 2.0 * static_cast<double>(n) + 1.0, 0.02,
                           "a cylinder's maxima in the ratios 1:3:5 [F06]");
}

double largest_between(const BoreImpedance& bore, double low, double high)
{
    double largest = 0.0;
    for (double f = low; f <= high; f += GRID)
        largest = std::max(largest, magnitude_at(bore, f));
    return largest;
}

void check_pvc(test::TestReport& report)
{
    // [SP08] Fig. 2: 1.2 m PVC pipes of 26, 38 and 50 mm, smooth walls
    std::vector<double> high;
    for (const double diameter : {0.026, 0.038, 0.050})
    {
        const BoreImpedance bore(cone(PVC_LENGTH, diameter, diameter, air_columns::SMOOTH_WALL_LOSS));
        high.push_back(largest_between(bore, QUALITY_BAND_LOW, QUALITY_BAND_HIGH));
        std::printf("  PVC %.0f mm: largest |Z| in 1-2 kHz %.2f MPa s/m3\n", diameter * 1e3, high.back() * 1e-6);
    }
    report.expect(high[0] > high[1] && high[1] > high[2], "a wider PVC pipe has less impedance in 1-2 kHz [SP08]");
    report.expect(high[0] >= WORST_HIGH_IMPEDANCE,
                  "the narrowest PVC pipe (2/10) is as high in 1-2 kHz as the worst instruments [SP08] [S07]");
}

void check_didgeridoo(test::TestReport& report)
{
    // the bore the lips are calibrated on: smooth, 40 mm at the lips, cylindrical, then flaring to 90 mm
    const BoreSignature s = BoreSignatureMeter::of(
        BoreImpedance({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS}));
    std::printf("  didgeridoo: f1 %.1f Hz, Z1 %.1f MPa s/m3, Z0 %.2f, Q1 %.1f, f2/f1 %.2f, max 1-2 kHz %.2f, "
                "lambda %.2f per kHz, harmonicity %.2f\n",
                s.first_resonance, s.first_peak * 1e-6, s.characteristic * 1e-6, s.first_quality, s.second_to_first,
                s.high_impedance * 1e-6, s.peak_decay * 1e3, s.harmonicity);
    report.expect(FIRST_RESONANCES.holds(s.first_resonance), "its first resonance is a measured one [S07]");
    report.expect(FIRST_PEAKS.holds(s.first_peak), "its first peak is as high as measured ones [S07]");
    report.expect(CHARACTERISTIC_IMPEDANCES.holds(s.characteristic),
                  "its characteristic impedance is a measured one [S07]");
    report.expect(FIRST_QUALITY_FACTORS.holds(s.first_quality), "its first peak is as sharp as measured ones [S07]");
    report.expect(SECOND_TO_FIRST.holds(s.second_to_first), "its second resonance stands where measured ones do [S07]");
    report.expect(FIRST_PEAK_RATIOS.holds(s.first_peak / s.characteristic),
                  "its first peak over its characteristic impedance as measured [S07]");
    report.expect(PEAK_DECAYS.holds(s.peak_decay), "its peaks fall with frequency as measured ones do [S07]");
    report.expect(HARMONICITIES.holds(s.harmonicity), "its resonances as harmonic as measured ones [S07]");
    report.expect(BoreSignatureMeter::measured(s), "all of it within the 38 instruments [S07]");
}
} // namespace

int main()
{
    test::TestReport report("bore_impedance");
    check_cylinder(report);
    check_chaining(report);
    check_truncated_cone(report);
    check_radiating_cylinder(report);
    check_pvc(report);
    check_didgeridoo(report);
    return report.finish();
}
