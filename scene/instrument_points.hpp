// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's radiating points as the scene's sources (models/instrument_placement.hpp): each point's pose, given
// in the instrument's axes, carried into the room's (scene/geometry/frame.hpp); its directivity kept. The scene shares
// its paths among them as among any sources: each point keeps its direct sound.
#pragma once

#include <span>
#include <vector>

#include "models/instrument_placement.hpp"
#include "models/source_placement.hpp"
#include "scene/geometry/frame.hpp"

namespace grms
{
class InstrumentPoints
{
public:
    // the instrument's points, in the room, added after `sources`
    static void place(const InstrumentPlacement& instrument, std::vector<SourcePlacement>& sources)
    {
        const Frame frame(instrument.pose);
        for (const SourcePlacement& point : instrument.points)
            sources.push_back({frame.to_room(point.pose), point.directivity});
    }

    // every instrument's points, in the room, one instrument after the other in their order
    static std::vector<SourcePlacement> in_room(std::span<const InstrumentPlacement> instruments)
    {
        std::vector<SourcePlacement> sources;
        for (const InstrumentPlacement& instrument : instruments)
            place(instrument, sources);
        return sources;
    }
};
} // namespace grms
