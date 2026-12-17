// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bore the composer asks for, held within what was measured (instruments/didgeridoo/bore_designer.hpp) on a
// SolverWorker's thread: finding the lengths a shape may take seeks two first resonances by secants, a quarter of a
// second, which the interface must not wait for. A design of the same shape as the last one held keeps its lengths:
// a step of its length alone is held at once.
#pragma once

#include "instruments/didgeridoo/bore_designer.hpp"
#include "kit/solver.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/held_bore.hpp"
#include "models/solved.hpp"

namespace grms::didgeridoo
{
class BoreHolder final : public Solver<BoreDesign, HeldBore>
{
public:
    HeldBore solve(const BoreDesign& wanted, const Solved<BoreDesign, HeldBore>* last) override
    {
        const BoreDesign shape = BoreDesigner::shaped(wanted);
        const MeasuredRange lengths = last != nullptr && BoreDesigner::same_shape(last->model.design, shape)
                                          ? last->model.lengths
                                          : BoreDesigner::lengths(shape);
        return {wanted, BoreDesigner::held(shape, lengths), lengths};
    }
};
} // namespace grms::didgeridoo
