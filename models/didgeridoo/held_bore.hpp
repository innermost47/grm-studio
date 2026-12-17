// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bore the composer asked for, held within what was measured (instruments/didgeridoo/bore_holder.hpp): the design
// asked for, the one held, and the lengths its shape may take, for the steps that follow.
#pragma once

#include "models/didgeridoo/bore_design.hpp"
#include "models/measured_range.hpp"

namespace grms::didgeridoo
{
struct HeldBore
{
    BoreDesign wanted;
    BoreDesign design;
    MeasuredRange lengths;

    bool operator==(const HeldBore&) const = default;
};
} // namespace grms::didgeridoo
