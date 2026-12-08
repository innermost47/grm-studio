// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The solver worker solves each new request once, patches from its last success, never retries a failure, lets the
// newest request win, and stops cleanly.
#include <atomic>
#include <stdexcept>
#include <vector>

#include "kit/solver.hpp"
#include "kit/solver_worker.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// what a request asks for: an instrument (expensive to solve) and a width (patched on the last model)
struct Request
{
    int instrument = 0;
    int width = 0;
    bool operator==(const Request&) const = default;
};

struct Sound
{
    int instrument = 0;
    int width = 0;
};

class CountingSolver : public Solver<Request, Sound>
{
public:
    Sound solve(const Request& request, const Solved<Request, Sound>* last) override
    {
        entered = true;
        while (held.load())
            std::this_thread::yield();
        if (request.instrument < 0)
        {
            ++failures;
            throw std::runtime_error("no such instrument");
        }
        if (last != nullptr && last->settings.instrument == request.instrument)
        {
            ++patches;
            Sound patched = last->model;
            patched.width = request.width;
            return patched;
        }
        ++full_solves;
        solved_instruments.push_back(request.instrument);
        return {request.instrument, request.width};
    }

    std::atomic<bool> held{false};    // holds the solve in progress, to stack requests behind it
    std::atomic<bool> entered{false}; // a solve has started
    std::atomic<int> full_solves{0};
    std::atomic<int> patches{0};
    std::atomic<int> failures{0};
    std::vector<int> solved_instruments; // worker thread only, read once the worker is idle
};

void check_requests(test::TestReport& report)
{
    CountingSolver solver;
    SolverWorker<Request, Sound> worker(solver);
    report.expect(worker.take() == nullptr && !worker.ready(), "nothing before the first request");

    worker.request({1, 0});
    worker.wait_idle();
    const Sound* sound = worker.take();
    report.expect(worker.ready() && sound != nullptr && sound->instrument == 1, "a request is solved and taken");
    report.expect(worker.shown_model() != nullptr && worker.shown_model()->instrument == 1,
                  "the model is shown to the other threads");

    worker.request({1, 0});
    worker.wait_idle();
    report.expect(solver.full_solves == 1 && solver.patches == 0, "the same settings are not solved again");

    worker.request({1, 5});
    worker.wait_idle();
    report.expect(solver.full_solves == 1 && solver.patches == 1 && worker.take()->width == 5,
                  "a change the last model can take is patched, not solved again");

    worker.request({-1, 0});
    worker.wait_idle();
    report.expect(worker.last_error().has_value(), "a failure is reported");
    report.expect(worker.take()->instrument == 1, "after a failure the audio keeps the last model");
    worker.request({-1, 0});
    worker.wait_idle();
    report.expect(solver.failures == 1, "settings that failed are not tried again");

    worker.request({1, 7});
    worker.wait_idle();
    report.expect(solver.full_solves == 2 && !worker.last_error().has_value(),
                  "after a failure nothing is patched: the next settings are solved in full");
}

void check_newest_wins(test::TestReport& report)
{
    CountingSolver solver;
    SolverWorker<Request, Sound> worker(solver);
    solver.held = true;
    worker.request({10, 0});
    while (!solver.entered.load())
        std::this_thread::yield();
    worker.request({11, 0});
    worker.request({12, 0});
    solver.held = false;
    worker.wait_idle();
    report.expect(solver.solved_instruments == std::vector<int>{10, 12},
                  "requests made during a solve are coalesced: only the newest is solved");
    report.expect(worker.take()->instrument == 12, "the newest model is taken");
}

void check_stop(test::TestReport& report)
{
    CountingSolver solver;
    {
        SolverWorker<Request, Sound> worker(solver);
        worker.request({3, 0});
    }
    report.expect(solver.full_solves <= 1, "the worker stops with a request pending, without hanging");
}
} // namespace

int main()
{
    test::TestReport report("solver_worker");
    check_requests(report);
    check_newest_wins(report);
    check_stop(report);
    return report.finish();
}
