// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan on the solver worker: what the worker shows is GRM Hand Pan v0.2.3's instrument, bit for bit, after a
// first request, after a change of stereo width (patched, no network solved) and after a change of scale (solved
// again). The engine renders offline.
#include <cstddef>
#include <memory>
#include <string>

#include "constants/handpan/scales.hpp"
#include "grm_hand_pan/core/instrument.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_solver.hpp"
#include "kit/offline_renderer.hpp"
#include "kit/solver_worker.hpp"
#include "support/handpan_comparison.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

static_assert(OfflineEngine<HandpanEngine, TimedTouch>, "the offline renderer plays the hand pan");

namespace
{
SolveRequest request_of(int scale, double width)
{
    SolveRequest request;
    request.settings.notes = SCALES[static_cast<std::size_t>(scale)].notes();
    request.settings.stereo_width = width;
    request.sample_rate = 48000.0;
    return request;
}

// the model the worker shows, against v0.2.3's instrument solved for the same request
bool shows(test::TestReport& report, const SolverWorker<SolveRequest, HandpanModel>& worker,
           const SolveRequest& request, const char* what)
{
    const std::shared_ptr<const HandpanModel> shown = worker.shown_model();
    if (!report.expect(shown != nullptr && !worker.last_error(), std::string(what) + ": a model is shown"))
        return false;
    const grmh::Model reference =
        grmh::solve_instrument(test::reference_settings_of(request.settings), request.sample_rate);
    test::Identical same;
    test::compare_fields(same, *shown, reference);
    test::compare_sound(same, shown->sound(), reference.sound());
    return same.expect(report, std::string(what) + ": the instrument of v0.2.3");
}
} // namespace

int main()
{
    test::TestReport report("handpan_solver");

    HandpanSolver solver;
    {
        SolverWorker<SolveRequest, HandpanModel> worker(solver);
        const SolveRequest kurd = request_of(0, STEREO_WIDTH_DEFAULT), wide = request_of(0, 1.0),
                           hijaz = request_of(3, 1.0);
        worker.request(kurd);
        worker.wait_idle();
        shows(report, worker, kurd, "a first request");
        worker.request(wide);
        worker.wait_idle();
        shows(report, worker, wide, "a wider stereo");
        worker.request(hijaz);
        worker.wait_idle();
        shows(report, worker, hijaz, "another scale");
    }

    // a change of width patches the last model and solves nothing: a mark left in the last model stays
    const SolveRequest kurd = request_of(0, 0.2), wide = request_of(0, 0.9);
    Solved<SolveRequest, HandpanModel> last{kurd, HandpanInstrument::solve(kurd.settings, kurd.sample_rate)};
    last.model.sound().fields[0].area = -1.0;
    const HandpanModel patched = solver.solve(wide, &last);
    const HandpanModel fresh = HandpanInstrument::solve(wide.settings, wide.sample_rate);
    bool gains = true;
    for (int i = 0; i < fresh.sound().field_count; ++i)
    {
        const auto f = static_cast<std::size_t>(i);
        gains = gains && patched.sound().fields[f].left_gain == fresh.sound().fields[f].left_gain &&
                patched.sound().fields[f].right_gain == fresh.sound().fields[f].right_gain;
    }
    report.expect(patched.sound().fields[0].area == -1.0 && gains,
                  "a change of width: the last model, its gains those of a fresh solve");
    report.expect(solver.solve(request_of(3, 0.9), &last).sound().fields[0].area > 0.0,
                  "a change of scale: solved again");
    SolveRequest faster = wide, on_lap = wide;
    faster.sample_rate = 96000.0;
    on_lap.settings.on_lap = true;
    report.expect(HandpanSolver::same_instrument(kurd, wide) && !HandpanSolver::same_instrument(wide, faster) &&
                      !HandpanSolver::same_instrument(wide, on_lap),
                  "the same instrument: every setting but the stereo width");
    return report.finish();
}
