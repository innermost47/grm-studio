// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Sound outside the audio thread: channels of one length, and their sample rate (rendered, written, read).
#pragma once

#include <cstddef>
#include <vector>

namespace grms
{
struct AudioBuffer
{
    std::vector<std::vector<float>> channels; // the first left
    double sample_rate = 0.0;                 // Hz

    std::size_t frames() const { return channels.empty() ? 0 : channels.front().size(); }
    double seconds() const { return sample_rate > 0.0 ? static_cast<double>(frames()) / sample_rate : 0.0; }
};
} // namespace grms
