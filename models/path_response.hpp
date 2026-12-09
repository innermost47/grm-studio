// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One way from a source to the listener's ears, designed on the solver thread (scene/listener/path_designer.hpp) and
// played on the audio thread (scene/listener/binaural_path.hpp): how long the sound travels, then what each ear
// hears of it.
#pragma once

#include <vector>

namespace grms
{
struct PathResponse
{
    double delay = 0.0;            // samples: the distance over the speed of sound
    std::vector<float> left, right; // each ear's response: the head, the air, the source's radiation, the spreading

    bool operator==(const PathResponse&) const = default;
};
} // namespace grms
