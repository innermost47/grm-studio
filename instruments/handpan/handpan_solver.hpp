// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan for the solver worker (kit/solver_worker.hpp): a request solves the instrument, unless only where the
// fields sound changed, which needs no network: the last model, its gains patched.
#pragma once

#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "instruments/handpan/stereo_layout.hpp"
#include "kit/solver.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/solved.hpp"

namespace grms::handpan
{
class HandpanSolver : public Solver<SolveRequest, HandpanModel>
{
public:
    HandpanModel solve(const SolveRequest& request, const Solved<SolveRequest, HandpanModel>* last) override
    {
        if (last != nullptr && same_instrument(request, last->settings))
        {
            HandpanModel patched = last->model;
            StereoLayout::apply(patched.sound(), request.settings.notes, request.settings.stereo_width);
            return patched;
        }
        return HandpanInstrument::solve(request.settings, request.sample_rate);
    }

    // two requests that differ by the stereo width at most: the same networks, the same instrument
    static bool same_instrument(const SolveRequest& a, const SolveRequest& b)
    {
        SolveRequest widened = b;
        widened.settings.stereo_width = a.settings.stereo_width;
        return a == widened;
    }
};
} // namespace grms::handpan
