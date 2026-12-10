// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Designs the way from a source to the listener's ears, on the solver thread. The source is seen from the head: its
// direction picks the measured response nearest it (scene/listener/hrir_grid.hpp). The listener is seen from the
// source: that direction says what the source radiates toward the head. Along the way, the sound spreads (the reference
// distance over the distance) and the air takes its share at each frequency (modules/propagation/air_absorption.hpp,
// worked out once per frequency for every path). These weights are real and smooth in frequency: applied to the head's
// response in a transform four times longer, their kernel stays short around the response's start, which the head's
// lead (the measured responses start after a few dozen samples) leaves room for. The delay is the distance over the
// speed of sound. A reflection is designed the same way from its image source (scene/room/image_sources.hpp), with what
// the walls leave of it (scene/listener/path_filter.hpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <span>
#include <vector>

#include "constants/scene.hpp"
#include "kit/fft.hpp"
#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/image_source.hpp"
#include "models/path_response.hpp"
#include "models/pose.hpp"
#include "modules/propagation/air_absorption.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "scene/geometry/frame.hpp"
#include "scene/geometry/spherical.hpp"
#include "scene/listener/hrir_grid.hpp"
#include "scene/listener/path_filter.hpp"
#include "scene/listener/unfiltered.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class PathDesigner
{
public:
    // `head` must outlive the designer; the air is the same for every path it designs
    PathDesigner(const HrirSet& head, const AirConditions& air)
        : head_(head), grid_(head), air_(air), size_(Fft::size_for(scene::PATH_TRANSFORM_FACTOR * head.length))
    {
        frequencies_.resize(size_ / 2 + 1);
        air_nepers_.resize(frequencies_.size());
        for (std::size_t k = 0; k < frequencies_.size(); ++k)
        {
            frequencies_[k] = static_cast<double>(k) * head_.sample_rate / static_cast<double>(size_);
            air_nepers_[k] = AirAbsorption::nepers_per_metre(frequencies_[k], air_);
        }
    }

    // the direct sound
    PathResponse design(const Pose& source, const Directivity& directivity, const Pose& listener) const
    {
        static const Unfiltered direct;
        return design(ImageSource{source.position, {}, {}, {}}, source, directivity, listener, direct);
    }

    // the sound of `source` that seems to come from `image`, with what `obstacles` leave of it: it arrives from the
    // image, and left the source toward the listener as seen from the image, mirrored back along the axes the image
    // is mirrored on
    PathResponse design(const ImageSource& image, const Pose& source, const Directivity& directivity,
                        const Pose& listener, const PathFilter& obstacles) const
    {
        const SphericalPosition where = arrival(image, listener);
        const std::size_t measured = grid_.nearest(spherical::direction_of(where));
        const std::vector<double> weight = weights(image, source, directivity, listener, obstacles, where.distance);
        PathResponse path;
        path.delay = where.distance / SoundSpeed::of(air_) * head_.sample_rate;
        weigh(head_.left_of(measured), head_.right_of(measured), weight, path);
        return path;
    }

    // what a white sound keeps along the same path, before the head: the mean of the squared weights over the
    // frequencies. How much of a source a path carries, to rank the paths of a scene (scene/path_allocation.hpp)
    double energy(const ImageSource& image, const Pose& source, const Directivity& directivity, const Pose& listener,
                  const PathFilter& obstacles) const
    {
        const std::vector<double> weight =
            weights(image, source, directivity, listener, obstacles, arrival(image, listener).distance);
        double sum = 0.0;
        for (const double w : weight)
            sum += w * w;
        return sum / static_cast<double>(weight.size());
    }

    const HrirGrid& grid() const { return grid_; }

    // the frequencies the weights are worked out at (Hz): from 0 to half the sample rate, the transform's bins
    std::span<const double> frequencies() const { return frequencies_; }

private:
    // where `image` stands around the listener's head
    static SphericalPosition arrival(const ImageSource& image, const Pose& listener)
    {
        return spherical::position_of(Frame(listener).to_local(image.position));
    }

    // what reaches the listener of each frequency's pressure: spreading over `distance`, the source's radiation toward
    // the path's departure, the obstacles, the air
    std::vector<double> weights(const ImageSource& image, const Pose& source, const Directivity& directivity,
                                const Pose& listener, const PathFilter& obstacles, double distance) const
    {
        Vector3 departure{listener.position.x - image.position.x, listener.position.y - image.position.y,
                          listener.position.z - image.position.z};
        if (image.mirrored[0])
            departure.x = -departure.x;
        if (image.mirrored[1])
            departure.y = -departure.y;
        if (image.mirrored[2])
            departure.z = -departure.z;
        const Vector3 radiated =
            spherical::direction_of(spherical::position_of(Frame(source).turned_to_local(departure)));
        const double spreading = scene::SOURCE_REFERENCE_DISTANCE / std::max(distance, scene::MIN_PATH_DISTANCE);
        std::vector<double> weight(frequencies_.size());
        for (std::size_t k = 0; k < weight.size(); ++k)
            weight[k] = spreading * directivity.gain(frequencies_[k], radiated) * obstacles.gain(k) *
                        std::exp(-air_nepers_[k] * distance);
        return weight;
    }

    // both ears' responses with their spectra multiplied by `weight`, in one transform: the left ear as the real part,
    // the right as the imaginary. The weight is real and the same at -f and f, so each part stays its own ear's
    void weigh(std::span<const float> left, std::span<const float> right, const std::vector<double>& weight,
               PathResponse& path) const
    {
        std::vector<std::complex<double>> spectrum(size_);
        for (std::size_t n = 0; n < left.size(); ++n)
            spectrum[n] = {left[n], right[n]};
        Fft::transform(spectrum, false);
        for (std::size_t k = 0; k < size_; ++k)
            spectrum[k] *= weight[k <= size_ / 2 ? k : size_ - k];
        Fft::transform(spectrum, true);
        path.left.resize(left.size());
        path.right.resize(right.size());
        for (std::size_t n = 0; n < left.size(); ++n)
        {
            path.left[n] = static_cast<float>(spectrum[n].real());
            path.right[n] = static_cast<float>(spectrum[n].imag());
        }
    }

    const HrirSet& head_;
    HrirGrid grid_;
    AirConditions air_;
    std::size_t size_;
    std::vector<double> frequencies_, air_nepers_;
};
} // namespace grms
