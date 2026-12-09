// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source in its room, as the listener hears it (scene/scene_designer.hpp): its paths up to the mixing time, the
// direct sound first then its image sources nearest first, where the room's late reverberation takes over, and what
// it sends into it.
#pragma once

#include <vector>

#include "models/source_path.hpp"
#include "models/tail_send.hpp"

namespace grms
{
struct SourceDesign
{
    std::vector<SourcePath> paths;
    double transition = 0.0; // s after the direct sound: the paths end, the tail takes over (the mixing time at most)
    TailSend send;

    bool operator==(const SourceDesign&) const = default;
};
} // namespace grms
