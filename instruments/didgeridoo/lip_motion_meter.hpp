// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The lips' motion read from a steady drone (models/didgeridoo/lip_motion.hpp), the whole record weighted by a Hann
// window. It reads the opening, negative while the lips are pressed together, so that it closes between samples too:
// the frequency from the opening's upward crossings of its mean (interpolated between samples), their times against
// their count in a weighted least-squares line; the fraction of time open (the opening taken as the straight line
// through its samples, its zeros interpolated); the mean flow and the mean pressure in the mouth, weighted
// averages; the open area's harmonics, its windowed Fourier sums at each multiple of the frequency, their fall fitted in
// log-log as [F06] Eq. (8) states it; the widest opening, the vertex of the parabola through the widest sample and its
// neighbours. A drone is never perfectly steady: a window with hard ends would jump each time a cycle enters or leaves
// it. Here a crossing enters with no weight, nothing is counted in whole samples, and every reading changes smoothly
// with what the lips do, which the lips' network needs to descend (instruments/didgeridoo/lip_calibration_solver.hpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>

#include "models/didgeridoo/lip_motion.hpp"

namespace grms::didgeridoo
{
class LipMotionMeter
{
public:
    static constexpr int HARMONICS = 5;

    // opening: m2, negative while pressed together
    static LipMotion of(std::span<const double> opening, std::span<const double> flow, std::span<const double> mouth,
                        double sample_rate)
    {
        LipMotion motion;
        if (opening.size() < 3)
            return motion;
        const Hann hann{static_cast<double>(opening.size() - 1)};
        const double period = crossing_period(opening, hann);
        if (!(period > 0.0))
            return motion;
        motion.frequency = sample_rate / period;
        double weights = 0.0, open = 0.0, flow_sum = 0.0, mouth_sum = 0.0;
        for (std::size_t i = 0; i + 1 < opening.size(); ++i)
        {
            const double a = opening[i], b = opening[i + 1];
            const double piece = hann(static_cast<double>(i) + 0.5);
            weights += piece;
            // the open part of the piece, weighted at its middle
            if (a > 0.0 && b > 0.0)
                open += piece;
            else if (a > 0.0)
                open += a / (a - b) * hann(static_cast<double>(i) + 0.5 * a / (a - b));
            else if (b > 0.0)
                open += b / (b - a) * hann(static_cast<double>(i + 1) - 0.5 * b / (b - a));
            flow_sum += piece * 0.5 * (flow[i] + flow[i + 1]);
            mouth_sum += piece * 0.5 * (mouth[i] + mouth[i + 1]);
        }
        motion.open_fraction = open / weights;
        motion.mean_flow = flow_sum / weights;
        motion.mouth_pressure = mouth_sum / weights;
        motion.peak_area = widest(opening);
        // ln s_n = c + slope ln n, least squares over n = 1..HARMONICS
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (int n = 1; n <= HARMONICS; ++n)
        {
            std::complex<double> sum{};
            const double step = 2.0 * std::numbers::pi * n / period;
            for (std::size_t i = 0; i < opening.size(); ++i)
            {
                const auto t = static_cast<double>(i);
                sum += hann(t) * std::max(opening[i], 0.0) * std::polar(1.0, -step * t);
            }
            const double x = std::log(static_cast<double>(n)), y = std::log(std::abs(sum));
            sx += x;
            sy += y;
            sxx += x * x;
            sxy += x * y;
        }
        motion.harmonic_slope = (HARMONICS * sxy - sx * sy) / (HARMONICS * sxx - sx * sx);
        return motion;
    }

private:
    // the Hann window over a record of `length` samples, at a fractional sample index
    struct Hann
    {
        double length;
        double operator()(double t) const
        {
            const double s = std::sin(std::numbers::pi * t / length);
            return s * s;
        }
    };

    // in samples: the slope of the opening's upward crossings of its mean against their count, each weighted by the window at
    // its time; 0 without two crossings
    static double crossing_period(std::span<const double> opening, const Hann& hann)
    {
        double mean = 0.0;
        for (const double a : opening)
            mean += a;
        mean /= static_cast<double>(opening.size());
        double sw = 0.0, sk = 0.0, st = 0.0, skk = 0.0, skt = 0.0;
        int crossings = 0;
        for (std::size_t i = 1; i < opening.size(); ++i)
            if (opening[i - 1] < mean && opening[i] >= mean)
            {
                const double t = static_cast<double>(i - 1) + (mean - opening[i - 1]) / (opening[i] - opening[i - 1]);
                const double w = hann(t), k = crossings++;
                sw += w;
                sk += w * k;
                st += w * t;
                skk += w * k * k;
                skt += w * k * t;
            }
        const double spread = sw * skk - sk * sk;
        return crossings < 2 || !(spread > 0.0) ? 0.0 : (sw * skt - sk * st) / spread;
    }

    // the widest opening: the vertex of the parabola through the widest sample and its neighbours
    static double widest(std::span<const double> opening)
    {
        const auto top = static_cast<std::size_t>(std::max_element(opening.begin(), opening.end()) - opening.begin());
        if (top == 0 || top + 1 >= opening.size())
            return opening[top];
        const double left = opening[top - 1], middle = opening[top], right = opening[top + 1];
        const double curvature = left - 2.0 * middle + right;
        if (curvature >= 0.0)
            return middle;
        const double shift = 0.5 * (left - right) / curvature;
        return middle - 0.25 * (left - right) * shift;
    }
};
} // namespace grms::didgeridoo
