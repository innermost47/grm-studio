// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column's impedance measured as [S07] measured its 38 instruments (models/didgeridoo/bore_signature.hpp):
// the maxima from 20 Hz to 3 kHz as the search grid shows them (the first refined to its half-power points), Z0 the geometric mean of Z1 and the minimum that follows it, lambda by linear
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

#include "constants/air_columns.hpp"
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
    static constexpr std::size_t REGRESSED_MAXIMA = 6;
    static constexpr double FIRST_PEAK_SPAN = 3.0; // half-power widths on either side of the first peak

    static BoreSignature of(const BoreImpedance& bore)
    {
        const auto magnitude = [&](double f) { return std::abs(bore.input(2.0 * std::numbers::pi * f)); };
        auto peaks = ImpedancePeaks::humps(magnitude, LOWEST, HIGHEST, air_columns::PEAK_SEARCH);
        BoreSignature s;
        if (peaks.size() < 2)
            return s;
        // the first peak, the one Q1 and Z1 are read on, measured as [S07] did: its half-power points found
        const double width = peaks[0].frequency / peaks[0].quality;
        const auto first = ImpedancePeaks::maxima(magnitude, peaks[0].frequency - FIRST_PEAK_SPAN * width,
                                                  peaks[0].frequency + FIRST_PEAK_SPAN * width,
                                                  air_columns::PEAK_SEARCH);
        if (first.size() == 1)
            peaks[0] = first.front();
        const auto minima =
            ImpedancePeaks::minima(magnitude, peaks[0].frequency, peaks[1].frequency, air_columns::PEAK_SEARCH);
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
        // the largest in the band: at one of its maxima, or at an edge
        s.high_impedance = std::max(magnitude(QUALITY_BAND_LOW), magnitude(QUALITY_BAND_HIGH));
        for (const ImpedancePeak& peak : peaks)
            if (peak.frequency >= QUALITY_BAND_LOW && peak.frequency <= QUALITY_BAND_HIGH)
                s.high_impedance = std::max(s.high_impedance, peak.magnitude);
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
