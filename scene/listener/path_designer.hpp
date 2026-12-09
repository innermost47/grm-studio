// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Designs the way from a source to the listener's ears, on the solver thread. The source is seen from the head: its
// direction picks the measured response nearest it (scene/listener/hrir_grid.hpp). The listener is seen from the
// source: that direction says what the source radiates toward the head. Along the way, the sound spreads (the
// reference distance over the distance) and the air takes its share at each frequency
// (modules/propagation/air_absorption.hpp). These weights are real and smooth in frequency: applied to the head's
// response in a transform four times longer, their kernel stays short around the response's start, which the head's
// lead (the measured responses start after a few dozen samples) leaves room for. The delay is the distance over the
// speed of sound.
#pragma once

#include <algorithm>
#include <complex>
#include <cstddef>
#include <span>
#include <vector>

#include "constants/scene.hpp"
#include "kit/fft.hpp"
#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/path_response.hpp"
#include "models/pose.hpp"
#include "modules/propagation/air_absorption.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "scene/geometry/frame.hpp"
#include "scene/geometry/spherical.hpp"
#include "scene/listener/hrir_grid.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class PathDesigner
{
public:
    explicit PathDesigner(const HrirSet& head)
        : head_(head), grid_(head), size_(Fft::size_for(scene::PATH_TRANSFORM_FACTOR * head.length))
    {
    }

    PathResponse design(const Pose& source, const Directivity& directivity, const Pose& listener,
                        const AirConditions& air) const
    {
        const Vector3 seen_from_head = Frame(listener).to_local(source.position);
        const SphericalPosition where = spherical::position_of(seen_from_head);
        const double distance = where.distance;
        const std::size_t measured = grid_.nearest(spherical::direction_of(where));

        const SphericalPosition toward = spherical::position_of(Frame(source).to_local(listener.position));
        const Vector3 radiated = spherical::direction_of(toward);
        const double spreading = scene::SOURCE_REFERENCE_DISTANCE / std::max(distance, scene::MIN_PATH_DISTANCE);

        std::vector<double> weight(size_ / 2 + 1);
        for (std::size_t k = 0; k < weight.size(); ++k)
        {
            const double f = static_cast<double>(k) * head_.sample_rate / static_cast<double>(size_);
            weight[k] = spreading * directivity.gain(f, radiated) * AirAbsorption::amplitude_after(distance, f, air);
        }

        PathResponse path;
        path.delay = distance / SoundSpeed::of(air) * head_.sample_rate;
        path.left = weighted(head_.left_of(measured), weight);
        path.right = weighted(head_.right_of(measured), weight);
        return path;
    }

    const HrirGrid& grid() const { return grid_; }

private:
    // the response with its spectrum multiplied by `weight` (real, the same for positive and negative frequencies)
    std::vector<float> weighted(std::span<const float> response, const std::vector<double>& weight) const
    {
        std::vector<std::complex<double>> spectrum(size_);
        for (std::size_t n = 0; n < response.size(); ++n)
            spectrum[n] = response[n];
        Fft::transform(spectrum, false);
        for (std::size_t k = 0; k < size_; ++k)
            spectrum[k] *= weight[k <= size_ / 2 ? k : size_ - k];
        Fft::transform(spectrum, true);
        std::vector<float> out(response.size());
        for (std::size_t n = 0; n < out.size(); ++n)
            out[n] = static_cast<float>(spectrum[n].real());
        return out;
    }

    const HrirSet& head_;
    HrirGrid grid_;
    std::size_t size_;
};
} // namespace grms
