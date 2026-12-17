// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo for the solver worker (kit/solver_worker.hpp): the bore asked for (models/didgeridoo/bore_request.hpp)
// held within what was measured (instruments/didgeridoo/bore_designer.hpp), smooth or eaten by its tree
// (instruments/didgeridoo/termite_bore.hpp, a few seconds), made into its free modes over the band the lips were
// calibrated on. A bore with more modes than the audio thread has room for is refused.
#pragma once

#include <numbers>
#include <stdexcept>

#include "constants/didgeridoo/bore.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/termite_bore.hpp"
#include "kit/solver.hpp"
#include "models/bore_profile.hpp"
#include "models/didgeridoo/bore_request.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/solved.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"

namespace grms::didgeridoo
{
class DidgeridooSolver : public Solver<BoreRequest, DidgeridooModel>
{
public:
    DidgeridooModel solve(const BoreRequest& request, const Solved<BoreRequest, DidgeridooModel>* last) override
    {
        if (last != nullptr && last->settings == request)
            return last->model;
        const BoreProfile bore = profile(request);
        const double end = bore.segments.back().exit_diameter;
        DidgeridooModel model{BoreModes::of(BoreImpedance(bore, request.air), BAND_LOW, BAND_HIGH), 0.0,
                              std::numbers::pi * end * end / 4.0};
        if (model.bore.input.poles.empty() || model.bore.input.poles.size() > MAX_BORE_MODES)
            throw std::runtime_error("the bore has more free modes than the audio thread has room for");
        for (const BoreSegment& segment : bore.segments)
            model.length += segment.length;
        return model;
    }

    // the column a request asks for
    static BoreProfile profile(const BoreRequest& request)
    {
        const BoreDesign held = BoreDesigner::held(request.design);
        return request.wall == BoreWall::termite ? TermiteBore::of(held, request.tree) : BoreDesigner::profile(held);
    }
};
} // namespace grms::didgeridoo
