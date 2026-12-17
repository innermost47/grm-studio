// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What an instrument tells the Feel (modules/feel): its lanes, and the shapes a recipe can write on each, by name.
// Everything else of the Feel is common to every instrument, its roll too.
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "models/feel/lane_shape.hpp"
#include "models/feel/lane_spec.hpp"

namespace grms::feel
{
class FeelInstrument
{
public:
    virtual ~FeelInstrument() = default;

    virtual std::span<const LaneSpec> lanes() const = 0;
    virtual std::span<const LaneShape> shapes(std::size_t lane) const = 0;

    // the shape of `lane` named so, or none
    const LaneShape* shape(std::size_t lane, std::string_view name) const
    {
        for (const LaneShape& s : shapes(lane))
            if (s.name == name)
                return &s;
        return nullptr;
    }
};
} // namespace grms::feel
