// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The four ear filters of a room's tail (models/tail_ears.hpp) from what the head makes of a diffuse field
// (scene/listener/diffuse_field.hpp): each ear's power P_L, P_R and their coherence Phi. [MF09] eq. (2)-(4) mixes two
// reverberations uncorrelated and of equal power as h_L (u r1 + v r2), h_R (u r1 - v r2); the same mix seen in the
// basis turned by 45 degrees is h_L (a r1 + b r2), h_R (b r1 + a r2), a = cos(phi), b = sin(phi), sin(2 phi) = Phi.
// The network's outputs are uncorrelated and of equal power only on average: at low frequency in a small room every
// line rings nearly in phase and their correlation rho nears 1 (models/tail_levels.hpp, by octave, a smooth curve
// between octaves: kit/octave_curve.hpp). Each output is first brought to the mean power; then the symmetric mix keeps
// both ears at the same power whatever rho, and gives them the coherence (Phi' + rho) / (1 + Phi' rho): it asks
// Phi' = (Phi - rho) / (1 - Phi rho), and a gain 1 / sqrt(1 + Phi' rho) keeps each ear's power. [MF09] divides P by
// the reverberator's own spectrum; here the network's level is set separately, band by band
// (scene/room/tail_send_design.hpp), so the ears take the head's diffuse-field power as it is, at the scale its
// responses give the direct sound. Each filter is the inverse transform of its magnitude, made causal by half its
// length: a linear phase, the same for all four, so their mixes keep the coherence asked.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <span>
#include <vector>

#include "constants/room_tail.hpp"
#include "kit/fft.hpp"
#include "kit/octave_curve.hpp"
#include "models/tail_ears.hpp"
#include "models/tail_levels.hpp"
#include "scene/listener/diffuse_field.hpp"

namespace grms
{
class TailEarsDesign
{
public:
    static TailEars design(const DiffuseField& field, const TailLevels& levels)
    {
        const std::size_t measured = levels.measured();
        std::array<double, room_tail::BANDS> log_first{}, log_second{}, correlation{};
        for (std::size_t b = 0; b < measured; ++b)
        {
            log_first[b] = std::log(levels.first[b]);
            log_second[b] = std::log(levels.second[b]);
            correlation[b] = levels.cross[b] / std::sqrt(levels.first[b] * levels.second[b]);
        }
        const auto curve = [&](const std::array<double, room_tail::BANDS>& values, double f) {
            return OctaveCurve::at(std::span<const double>(values.data(), measured), room_tail::BAND_CENTRES[0], f);
        };

        const std::size_t bins = field.size() / 2 + 1;
        std::vector<double> first_left(bins), second_left(bins), first_right(bins), second_right(bins);
        for (std::size_t k = 0; k < bins; ++k)
        {
            const double f = field.frequency(k);
            const double first = std::exp(curve(log_first, f)), second = std::exp(curve(log_second, f));
            const double mean = 0.5 * (first + second);
            const double to_mean_first = std::sqrt(mean / first), to_mean_second = std::sqrt(mean / second);
            const double rho = std::clamp(curve(correlation, f), -MAX_CORRELATION, MAX_CORRELATION);
            const double phi = field.coherence(k);
            const double asked = (phi - rho) / (1.0 - phi * rho);
            const double angle = 0.5 * std::asin(std::clamp(asked, -1.0, 1.0));
            const double gain = 1.0 / std::sqrt(1.0 + asked * rho);
            const double a = gain * std::cos(angle), b = gain * std::sin(angle);
            const double left = std::sqrt(field.left_power(k)), right = std::sqrt(field.right_power(k));
            first_left[k] = left * a * to_mean_first;
            second_left[k] = left * b * to_mean_second;
            first_right[k] = right * b * to_mean_first;
            second_right[k] = right * a * to_mean_second;
        }
        TailEars ears;
        ears.first_left = linear_phase(first_left, field.size());
        ears.second_left = linear_phase(second_left, field.size());
        ears.first_right = linear_phase(first_right, field.size());
        ears.second_right = linear_phase(second_right, field.size());
        ears.latency = static_cast<double>(field.size() / 2);
        return ears;
    }

private:
    // two outputs this correlated are the same signal: none of the test rooms comes near it
    static constexpr double MAX_CORRELATION = 0.999;

    // the real, even response of a magnitude given at bins 0 ... size / 2, delayed by size / 2
    static std::vector<float> linear_phase(const std::vector<double>& magnitude, std::size_t size)
    {
        std::vector<std::complex<double>> spectrum(size);
        for (std::size_t k = 0; k < size; ++k)
            spectrum[k] = magnitude[k <= size / 2 ? k : size - k];
        Fft::transform(spectrum, true);
        std::vector<float> response(size);
        for (std::size_t n = 0; n < size; ++n)
            response[n] = static_cast<float>(spectrum[(n + size / 2) % size].real());
        return response;
    }
};
} // namespace grms
