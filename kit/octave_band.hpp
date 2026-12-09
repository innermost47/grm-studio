// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An octave band cut from the spectrum of a whole signal, one that starts and ends in silence: a zero-phase weight
// cos^2(pi / 2 log2(f / fc)) from fc / 2 to 2 fc (neighbouring octaves sum to 1), back in time by the inverse
// transform. A short frame would cut the signal and smear what it holds over every frequency: where the octaves decay
// at very different rates, as in a dead room, a late frame then holds more of the slower octaves' leak than of its own
// octave. Cut from the whole spectrum, an octave holds only its frequencies, spread in time over the weight's short
// response. A real signal can carry another in its imaginary part: real weights keep the two apart. Allocates: not
// for the audio thread.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <vector>

#include "kit/fft.hpp"

namespace grms
{
class OctaveBand
{
public:
    // the band's weight at `frequency` (Hz, of either sign)
    static double weight(double frequency, double centre)
    {
        const double octaves = std::log2(std::fabs(frequency) / centre);
        if (!(std::fabs(octaves) < 1.0))
            return 0.0;
        const double c = std::cos(0.5 * std::numbers::pi * octaves);
        return c * c;
    }

    // the frequency of bin k of a transform of `size` points, negative past the middle
    static double frequency(std::size_t k, std::size_t size, double sample_rate)
    {
        const double signed_k =
            k <= size / 2 ? static_cast<double>(k) : static_cast<double>(k) - static_cast<double>(size);
        return signed_k * sample_rate / static_cast<double>(size);
    }

    // the band of the signal whose transform is `spectrum`, back in time
    static std::vector<std::complex<double>> cut(const std::vector<std::complex<double>>& spectrum, double centre,
                                                 double sample_rate)
    {
        std::vector<std::complex<double>> band(spectrum.size());
        for (std::size_t k = 0; k < spectrum.size(); ++k)
            band[k] = weight(frequency(k, spectrum.size(), sample_rate), centre) * spectrum[k];
        Fft::transform(band, true);
        return band;
    }
};
} // namespace grms
