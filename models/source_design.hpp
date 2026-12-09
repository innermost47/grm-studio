// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source in its room, as the listener hears it (scene/scene_designer.hpp): its paths up to the mixing time, the
// direct sound first then its image sources nearest first, and what it sends into the room's late reverberation.
#pragma once

#include <vector>

#include "models/source_path.hpp"
#include "models/tail_send.hpp"

namespace grms
{
struct SourceDesign
{
    std::vector<SourcePath> paths;
    TailSend send;

    bool operator==(const SourceDesign&) const = default;
};
} // namespace grms
