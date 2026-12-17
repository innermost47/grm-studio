// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bore the composer asks for, held on a worker (instruments/didgeridoo/bore_holder.hpp): what BoreDesigner::held
// gives, bit for bit, for bores too narrow, too flared, too long or too short; a step of its length alone held at
// once from the lengths its shape keeps; and on a SolverWorker, the interface never waiting.
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/bore_holder.hpp"
#include "kit/solver_worker.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

int main()
{
    test::TestReport report("bore_holder");

    BoreHolder holder;
    const std::vector<BoreDesign> asked{
        BoreDesign{},
        BoreDesign{1.5, 0.010, 0.090, 2.0 / 3.0}, // a mouth no lips seal
        BoreDesign{1.5, 0.040, 0.300, 0.5},       // flaring beyond the 38
        BoreDesign{4.0, 0.035, 0.060, 0.8},       // too long for a first resonance measured
        BoreDesign{0.6, 0.045, 0.100, 0.0},       // too short, a cone from the mouth
    };
    bool same = true;
    for (const BoreDesign& design : asked)
    {
        const HeldBore held = holder.solve(design, nullptr);
        same = same && held.wanted == design && held.design == BoreDesigner::held(design) &&
               held.lengths == BoreDesigner::lengths(BoreDesigner::shaped(design));
    }
    report.expect(same, "held on its own = BoreDesigner::held, bit for bit, whatever was asked");

    // the length stepped alone: the lengths of its shape kept, nothing sought again
    const BoreDesign first{};
    const Solved<BoreDesign, HeldBore> last{first, holder.solve(first, nullptr)};
    BoreDesign longer = first;
    longer.length += 0.05;
    const auto t0 = std::chrono::steady_clock::now();
    const HeldBore stepped = holder.solve(longer, &last);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    BoreDesign beyond = first;
    beyond.length = 10.0;
    const HeldBore held_beyond = holder.solve(beyond, &last);
    report.expect(stepped.design == BoreDesigner::held(longer) && stepped.lengths == last.model.lengths && ms < 1.0 &&
                      held_beyond.design.length == last.model.lengths.high,
                  "its length stepped alone: held at once from the lengths its shape keeps (" + std::to_string(ms) +
                      " ms), held at the longest beyond them");

    // a wider mouth: its lengths sought again
    BoreDesign wider = first;
    wider.mouth_diameter += 0.002;
    const HeldBore reshaped = holder.solve(wider, &last);
    report.expect(reshaped.design == BoreDesigner::held(wider) && !(reshaped.lengths == last.model.lengths),
                  "its shape changed: its lengths sought again");

    // on a worker: asked, then taken once held
    SolverWorker<BoreDesign, HeldBore> worker(holder);
    worker.request(wider);
    worker.wait_idle();
    const HeldBore* taken = worker.take();
    report.expect(taken != nullptr && taken->wanted == wider && taken->design == reshaped.design,
                  "on a worker: asked, held, taken");
    return report.finish();
}
