// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument in the room: where it stands and faces, and the points it radiates from, each in the instrument's own
// axes (x its front, y its left, z its top) with its own directivity (a hand pan's fields and the Gu below them). The
// scene hears each point as a source (scene/instrument_points.hpp): moved and turned with the instrument.
#pragma once

#include <vector>

#include "models/pose.hpp"
#include "models/source_placement.hpp"

namespace grms
{
struct InstrumentPlacement
{
    Pose pose;
    std::vector<SourcePlacement> points;

    bool operator==(const InstrumentPlacement&) const = default;
};
} // namespace grms
