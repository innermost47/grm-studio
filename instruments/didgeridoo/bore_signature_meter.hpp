// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column's impedance measured as [S07] measured its 38 instruments (models/didgeridoo/bore_signature.hpp):
// the maxima from 20 Hz to 3 kHz, Z0 the geometric mean of Z1 and the minimum that follows it, lambda by linear
// regression on the logarithm of the first six maxima ("the first 3-6 maxima" [S07] Eq. (1)), the harmonicity the
// slope of the resonances against (2n - 1) f1 over the same six ("usually for the first 6 harmonics" [W24]); and
// whether each lies where theirs did.
#pragma once

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/didgeridoo/bore.hpp"
#include "models/didgeridoo/bore_signature.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/impedance_peaks.hpp"

namespace grms::didgeridoo
{
class BoreSignatureMeter
{
public:
    static constexpr double LOWEST = 20.0, HIGHEST = 3000.0; // Hz, [S07] measured to 3 kHz
    static constexpr double GRID = 0.25; // Hz, finer than the sharpest peak [S07] measured (Q 86 at 50 Hz: 0.6 Hz)
    static constexpr std::size_t REGRESSED_MAXIMA = 6;

    static BoreSignature of(const BoreImpedance& bore)
    {
        const auto magnitude = [&](double f) { return std::abs(bore.input(2.0 * std::numbers::pi * f)); };
        const auto peaks = ImpedancePeaks::maxima(magnitude, LOWEST, HIGHEST, GRID);
        BoreSignature s;
        if (peaks.size() < 2)
            return s;
        const auto minima = ImpedancePeaks::minima(magnitude, peaks[0].frequency, peaks[1].frequency, GRID);
        s.first_resonance = peaks[0].frequency;
        s.first_peak = peaks[0].magnitude;
        s.characteristic = std::sqrt(s.first_peak * magnitude(minima.front()));
        s.first_quality = peaks[0].quality;
        s.second_to_first = peaks[1].frequency / s.first_resonance;
        std::vector<double> frequencies, logs, odd;
        for (std::size_t i = 0; i < std::min(REGRESSED_MAXIMA, peaks.size()); ++i)
        {
            frequencies.push_back(peaks[i].frequency);
            logs.push_back(std::log(peaks[i].magnitude));
            odd.push_back((2.0 * static_cast<double>(i) + 1.0) * s.first_resonance);
        }
        s.peak_decay = -slope(frequencies, logs);
        s.harmonicity = slope(odd, frequencies);
        for (double f = QUALITY_BAND_LOW; f <= QUALITY_BAND_HIGH; f += GRID)
            s.high_impedance = std::max(s.high_impedance, magnitude(f));
        return s;
    }

    using Ranges = std::bitset<8>;

    // which of its values lie within what the 38 instruments of [S07] measured
    static Ranges held(const BoreSignature& s)
    {
        Ranges r;
        r[0] = FIRST_RESONANCES.holds(s.first_resonance);
        r[1] = FIRST_PEAKS.holds(s.first_peak);
        r[2] = CHARACTERISTIC_IMPEDANCES.holds(s.characteristic);
        r[3] = FIRST_QUALITY_FACTORS.holds(s.first_quality);
        r[4] = SECOND_TO_FIRST.holds(s.second_to_first);
        r[5] = FIRST_PEAK_RATIOS.holds(s.first_peak / s.characteristic);
        r[6] = PEAK_DECAYS.holds(s.peak_decay);
        r[7] = HARMONICITIES.holds(s.harmonicity);
        return r;
    }

    // every value within theirs
    static bool measured(const BoreSignature& s) { return held(s).all(); }

private:
    // the least-squares slope of y against x
    static double slope(const std::vector<double>& x, const std::vector<double>& y)
    {
        const auto n = static_cast<double>(x.size());
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            sx += x[i];
            sy += y[i];
            sxx += x[i] * x[i];
            sxy += x[i] * y[i];
        }
        return (n * sxy - sx * sy) / (n * sxx - sx * sx);
    }
};
} // namespace grms::didgeridoo
