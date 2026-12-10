// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scene solver (scene/scene_solver.hpp) designs only what a request changes, and what it keeps is what designing
// it again gives: through a run of requests (the first, the listener moved, a source added with another directivity,
// a source moved, the path budget changed, the room changed), every design equals the scene designer's own
// (scene/scene_designer.hpp), field for field; the scene's budget is shared by its sources; given the audio thread's
// time, the scene keeps within it. On the solver worker, the newest request is the one shown. A source without a
// directivity, a scene without a path budget, costs measured at another rate, are refused.
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "kit/solver_worker.hpp"
#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/scene_time.hpp"
#include "models/solved.hpp"
#include "models/source_placement.hpp"
#include "models/vector3.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "scene/sources/directivity.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "scene/time_budget.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;

// a directivity for the test: half the pressure behind the source
class HalfBehind final : public Directivity
{
public:
    double gain(double, const Vector3& direction) const override { return direction.x < 0.0 ? 0.5 : 1.0; }
};

// what the scene designer gives for `request`, designed from nothing
SceneDesign designed(const SceneDesigner& designer, const SceneRequest& request)
{
    SceneDesign design;
    design.room = designer.room();
    const std::vector<std::size_t> counts = SceneSolver::allocate(designer, request);
    for (std::size_t s = 0; s < request.sources.size(); ++s)
    {
        const SourcePlacement& placement = request.sources[s];
        design.sources.push_back(designer.source(placement.pose, *placement.directivity, request.listener, counts[s]));
    }
    return design;
}

bool refused(SceneSolver& solver, const SceneRequest& request)
{
    try
    {
        solver.solve(request, nullptr);
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }
    return false;
}

// solves `request` after `last`, which becomes it
SceneDesign next(SceneSolver& solver, const SceneRequest& request, Solved<SceneRequest, SceneDesign>& last)
{
    const SceneDesign design = solver.solve(request, &last);
    last = {request, design};
    return design;
}
} // namespace

int main()
{
    test::TestReport report("scene_solver");
    const HeadFiles heads(GRMS_SADIE2_DIR);
    const HrirSet kemar = SofaReader::load(*heads.at(ListenerHead::kemar, RATE));
    const AirConditions air;
    const ShoeboxRoom studio = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    const ShoeboxRoom live = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::live);
    const SceneDesigner in_studio(kemar, studio, air, RATE);
    const auto omni = std::make_shared<const Omnidirectional>();
    const auto half = std::make_shared<const HalfBehind>();

    SceneRequest request;
    request.room = studio;
    request.air = air;
    request.head = ListenerHead::kemar;
    request.sample_rate = RATE;
    request.listener = {{4.5, 3.0, 1.2}, 180.0};
    request.sources = {{{{3.0, 3.0, 0.8}}, omni}};
    request.path_budget = 256;

    SceneSolver solver(heads);
    Solved<SceneRequest, SceneDesign> last{request, solver.solve(request, nullptr)};
    report.expect(last.model == designed(in_studio, request), "the first request: the scene designer's design");

    report.expect(last.model.room_revision != 0 && last.model.source_revisions.size() == 1 &&
                      last.model.source_revisions[0] != 0,
                  "the first design carries revisions, none 0 (a design never set)");

    SceneDesign before = last.model;
    request.listener = {{5.0, 2.0, 1.2}, 150.0};
    report.expect(next(solver, request, last) == designed(in_studio, request),
                  "the listener moved: the room kept, the source designed again, as the designer gives them");
    report.expect(last.model.room_revision == before.room_revision &&
                      last.model.source_revisions[0] != before.source_revisions[0],
                  "the listener moved: the room's revision kept, the source's new");

    before = last.model;
    request.sources.push_back({{{2.0, 4.0, 1.0}, 90.0}, half});
    report.expect(next(solver, request, last) == designed(in_studio, request),
                  "a source added with another directivity: the first one kept, as the designer gives them");
    const bool first_kept = last.model.sources[0] == before.sources[0];
    report.expect(last.model.source_revisions.size() == 2 &&
                      (last.model.source_revisions[0] == before.source_revisions[0]) == first_kept &&
                      last.model.source_revisions[1] != 0 &&
                      last.model.source_revisions[1] != before.source_revisions[0],
                  "a source added: the first keeps its revision only if its design is kept (its share of the budget "
                  "may change), the new one has its own");

    before = last.model;
    request.sources[0].pose.position.x = 2.5;
    report.expect(next(solver, request, last) == designed(in_studio, request),
                  "a source moved: it alone designed again, as the designer gives them");
    report.expect(last.model.source_revisions[0] != before.source_revisions[0] &&
                      last.model.source_revisions[1] == before.source_revisions[1],
                  "a source moved: its revision new, the other's kept");

    request.path_budget = 64;
    const SceneDesign shared = next(solver, request, last);
    report.expect(shared == designed(in_studio, request),
                  "the path budget changed: the sources designed again, as the designer gives them");
    report.expect(shared.sources[0].paths.size() + shared.sources[1].paths.size() == 64 &&
                      shared.sources[0].paths.size() > 1 && shared.sources[1].paths.size() > 1,
                  "the scene's budget is shared by its sources");

    // the audio thread's time given (simulated costs: one thread, a path of 30 ns a sample, a fifth of the block)
    SceneTime time;
    time.costs.sample_rate = RATE;
    time.costs.block = 128;
    time.costs.model.tail = {1e-6, 0.01};
    time.costs.model.source = {5e-9, 0.05};
    time.costs.model.path = {3e-8, 0.01};
    time.costs.margin = 1.5;
    time.share = 0.2;
    request.time = time;
    const SceneDesign timed = next(solver, request, last);
    std::vector<std::size_t> counts;
    for (const SourceDesign& source : timed.sources)
        counts.push_back(source.paths.size());
    const TimeBudget budget(time);
    report.expect(timed == designed(in_studio, request) && budget.seconds(counts) <= budget.allowed() &&
                      counts[0] + counts[1] < 64,
                  "the audio thread's time given: fewer paths, within it, as the designer gives them");
    SceneRequest elsewhere = request;
    elsewhere.time->costs.sample_rate = 44100.0;
    report.expect(refused(solver, elsewhere), "costs measured at another sample rate are refused");

    request.room = live;
    const SceneDesigner in_live(kemar, live, air, RATE);
    report.expect(next(solver, request, last) == designed(in_live, request),
                  "the room changed: everything designed again, as the designer gives it");

    {
        SolverWorker<SceneRequest, SceneDesign> worker(solver);
        SceneRequest walked = request;
        worker.request(request);
        walked.sources[1].pose.position.y = 3.0;
        worker.request(walked);
        worker.wait_idle();
        const auto shown = worker.shown_model();
        report.expect(shown != nullptr && *shown == designed(in_live, walked),
                      "on the solver worker, the newest request is the one shown");
    }

    SceneRequest silent = request;
    silent.sources[0].directivity = nullptr;
    report.expect(refused(solver, silent), "a source without a directivity is refused");
    SceneRequest unbudgeted = request;
    unbudgeted.path_budget = 0;
    report.expect(refused(solver, unbudgeted), "a scene without a path budget is refused");
    return report.finish();
}
