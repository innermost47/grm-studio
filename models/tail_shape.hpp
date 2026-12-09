// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a room shapes what enters its network, the sum of every source's send (scene/room/tail_shape_design.hpp): the
// level its tail must start at, band by band, over the network's own, met by `count` identical absorption filters in
// cascade, each spanning no more than an equalizer meets (constants/room_tail.hpp).
#pragma once

#include <cstddef>

#include "models/absorption_settings.hpp"

namespace grms
{
struct TailShape
{
    AbsorptionSettings stage;
    std::size_t count = 0; // at most room_tail::MAX_SHAPE_STAGES

    bool operator==(const TailShape&) const = default;
};
} // namespace grms
