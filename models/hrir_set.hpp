// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A head's impulse responses, as a SOFA file gives them: for each measured position, what reaches the left ear and the
// right ear. Read once (scene/listener/sofa_reader.hpp), never on the audio thread.
#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "models/spherical_position.hpp"

namespace grms
{
struct HrirSet
{
    double sample_rate = 0.0;                // Hz
    std::size_t length = 0;                  // taps of each response
    std::vector<SphericalPosition> positions; // where each pair of responses was measured from
    std::vector<float> left, right;          // positions.size() * length, one response after another
    std::string license, listener, description; // the file's License, ListenerShortName and Comment

    std::span<const float> left_of(std::size_t position) const { return {left.data() + position * length, length}; }
    std::span<const float> right_of(std::size_t position) const { return {right.data() + position * length, length}; }
};
} // namespace grms
