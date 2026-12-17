// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo as the Feel sees it (modules/feel/feel_instrument.hpp): its seven lanes
// (instruments/didgeridoo/didgeridoo_lanes.hpp), and on each the common shapes then its own
// (instruments/didgeridoo/didgeridoo_shapes.hpp).
#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_shapes.hpp"
#include "modules/feel/common_shapes.hpp"
#include "modules/feel/feel_instrument.hpp"

namespace grms::didgeridoo
{
class DidgeridooFeel final : public feel::FeelInstrument
{
public:
    DidgeridooFeel()
    {
        for (std::size_t lane = 0; lane < DidgeridooLanes::COUNT; ++lane)
        {
            const auto common = feel::CommonShapes::all();
            const auto own = DidgeridooShapes::of(lane);
            shapes_[lane].assign(common.begin(), common.end());
            shapes_[lane].insert(shapes_[lane].end(), own.begin(), own.end());
        }
    }

    std::string_view kind() const override { return "didgeridoo"; }

    std::span<const feel::LaneSpec> lanes() const override { return DidgeridooLanes::specs(); }

    std::span<const feel::LaneShape> shapes(std::size_t lane) const override { return shapes_[lane]; }

private:
    std::array<std::vector<feel::LaneShape>, DidgeridooLanes::COUNT> shapes_;
};
} // namespace grms::didgeridoo
