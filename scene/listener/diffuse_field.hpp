// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a head makes of a diffuse field, sound arriving alike from every direction ([MF09] sect. 6,
// constants/room_tail.hpp): the power each ear receives, P_L and P_R, and the coherence between the ears,
// Phi = |sum L R*| / sqrt(sum |L|^2 sum |R|^2), at each frequency of the head's responses. [MF09] sums the directions
// of the set alike; a measured grid is rarely even (SADIE II: 24 rings of 400 directions and the two poles), so each
// direction here weighs the solid angle it stands for: the share of points evenly spread over the sphere
// (scene/geometry/sphere_sampling.hpp) whose nearest measured direction it is. On the solver thread, once per head.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

#include "constants/scene.hpp"
#include "kit/fft.hpp"
#include "models/hrir_set.hpp"
#include "scene/geometry/sphere_sampling.hpp"
#include "scene/listener/hrir_grid.hpp"

namespace grms
{
class DiffuseField
{
public:
    DiffuseField(const HrirSet& head, const HrirGrid& grid)
        : size_(Fft::size_for(head.length)), sample_rate_(head.sample_rate)
    {
        std::vector<double> weights(grid.size(), 0.0);
        const std::vector<Vector3> points = SphereSampling::fibonacci(scene::SPHERE_SAMPLES);
        for (const Vector3& point : points)
            weights[grid.nearest(point)] += 1.0 / static_cast<double>(points.size());

        const std::size_t bins = size_ / 2 + 1;
        left_.assign(bins, 0.0);
        right_.assign(bins, 0.0);
        std::vector<std::complex<double>> cross(bins);
        for (std::size_t i = 0; i < grid.size(); ++i)
        {
            if (weights[i] == 0.0)
                continue;
            const auto l = spectrum(head.left_of(i)), r = spectrum(head.right_of(i));
            for (std::size_t k = 0; k < bins; ++k)
            {
                left_[k] += weights[i] * std::norm(l[k]);
                right_[k] += weights[i] * std::norm(r[k]);
                cross[k] += weights[i] * l[k] * std::conj(r[k]);
            }
        }
        coherence_.resize(bins);
        for (std::size_t k = 0; k < bins; ++k)
            coherence_[k] = std::min(1.0, std::abs(cross[k]) / std::sqrt(left_[k] * right_[k]));
    }

    // the transform the spectra are taken at (the head's length, to a power of two), and its bins 0 ... size / 2
    std::size_t size() const { return size_; }
    double frequency(std::size_t bin) const
    {
        return static_cast<double>(bin) * sample_rate_ / static_cast<double>(size_);
    }
    double left_power(std::size_t bin) const { return left_[bin]; }
    double right_power(std::size_t bin) const { return right_[bin]; }
    double coherence(std::size_t bin) const { return coherence_[bin]; }

private:
    template <typename Samples> std::vector<std::complex<double>> spectrum(const Samples& response) const
    {
        std::vector<std::complex<double>> s(size_);
        for (std::size_t n = 0; n < response.size(); ++n)
            s[n] = response[n];
        Fft::transform(s, false);
        return s;
    }

    std::size_t size_;
    double sample_rate_;
    std::vector<double> left_, right_, coherence_;
};
} // namespace grms
