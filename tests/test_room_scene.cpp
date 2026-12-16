// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A source in the 8 m test studio, heard through the KU100 of SADIE II (scene/scene_designer.hpp,
// scene/room_scene.hpp): an impulse. Until the first reflection arrives, the scene is the direct sound alone, sample
// for sample; the first reflection then joins it; every path arrives within the direct sound plus the mixing time;
// after the last path has ended, the late reverberation is still heard in each ear; every sample is finite; two
// renders are the same, bit for bit; sources heard in parallel give the same bits. With a path budget, the nearest
// images are kept and the tail takes over where the first one left out arrives.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "constants/audio.hpp"
#include "kit/delay_line.hpp"
#include "kit/realtime_workers.hpp"
#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/source_design.hpp"
#include "models/source_path.hpp"
#include "scene/listener/binaural_path.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double TAIL_SECONDS = 0.2; // rendered past the last path's end
constexpr std::size_t BUDGETS[] = {64, 8};

struct Heard
{
    std::vector<float> left, right;
};

// each source an impulse, a sample later than the one before; heard by the audio thread alone, or with `workers`;
// the designs set at once, or staged (set by the threads that hear them)
Heard heard_through_scene(const SceneDesigner& designer, std::span<const SourceDesign> designs,
                          const AirConditions& air, std::size_t length, RealtimeWorkers* workers = nullptr,
                          bool staged = false)
{
    std::size_t paths = 0;
    for (const SourceDesign& design : designs)
        paths = std::max(paths, design.paths.size());
    RoomScene scene;
    scene.prepare(RATE, air, designs.size(), paths, designs.size() * paths, designer.max_delay(),
                  audio::OFFLINE_BLOCK_FRAMES);
    scene.use(workers);
    scene.set(designer.room());
    std::vector<std::vector<float>> impulses;
    std::vector<const float*> sources;
    for (std::size_t s = 0; s < designs.size(); ++s)
    {
        if (staged)
            scene.stage(s, designs[s]);
        else
            scene.set(s, designs[s]);
        impulses.emplace_back(length, 0.0f)[s] = 1.0f;
    }
    for (const std::vector<float>& impulse : impulses)
        sources.push_back(impulse.data());
    Heard heard{std::vector<float>(length, 0.0f), std::vector<float>(length, 0.0f)};
    scene.render(sources, heard.left.data(), heard.right.data(), static_cast<int>(length));
    return heard;
}

Heard heard_through_scene(const SceneDesigner& designer, const SourceDesign& design, const AirConditions& air,
                          std::size_t length)
{
    return heard_through_scene(designer, std::span<const SourceDesign>(&design, 1), air, length);
}

Heard heard_through_direct(const SceneDesigner& designer, const SourceDesign& source, std::size_t length)
{
    const auto count = static_cast<int>(length);
    BinauralPath path;
    path.prepare(RATE);
    path.set(source.paths.front().response);
    DelayLine past;
    past.prepare(BinauralPath::history(RATE, designer.max_delay(), count));
    std::vector<float> impulse(length, 0.0f);
    impulse[0] = 1.0f;
    past.write(impulse.data(), count);
    Heard heard{std::vector<float>(length, 0.0f), std::vector<float>(length, 0.0f)};
    path.render(past, heard.left.data(), heard.right.data(), count);
    return heard;
}

double energy(const std::vector<float>& x, std::size_t from, std::size_t to)
{
    double sum = 0.0;
    for (std::size_t n = from; n < to; ++n)
        sum += static_cast<double>(x[n]) * x[n];
    return sum;
}
} // namespace

int main()
{
    test::TestReport report("room_scene");
    const AirConditions air;
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::ku100, RATE));
    const SceneDesigner designer(head, RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio), air, RATE);
    const Omnidirectional omni;
    const Pose source{{3.0, 3.0, 0.8}};
    const Pose listener{{4.5, 3.0, 1.2}, 180.0};
    const SourceDesign design = designer.source(source, omni, listener, SceneDesigner::EVERY_IMAGE);

    double last_arrival = 0.0;
    for (const SourcePath& path : design.paths)
        last_arrival = std::max(last_arrival, path.response.delay);
    const double direct = design.paths.front().response.delay;
    report.expect(design.paths.size() > 1 && last_arrival <= direct + designer.mixing_time() * RATE + 1e-9,
                  std::to_string(design.paths.size()) + " paths, all arriving within the direct sound plus the "
                                                         "mixing time");
    report.expect(design.transition == designer.mixing_time(), "every image kept: the tail takes over at the mixing "
                                                               "time");

    // a budget: the nearest images, the tail taking over where the first one left out would have been heard
    for (const std::size_t budget : BUDGETS)
    {
        const SourceDesign budgeted = designer.source(source, omni, listener, budget);
        const bool nearest = budgeted.paths.size() == budget &&
                             std::equal(budgeted.paths.begin(), budgeted.paths.end(), design.paths.begin());
        const double left_out = (design.paths[budget].response.delay - direct) / RATE;
        report.expect(nearest && std::fabs(budgeted.transition - left_out) < 1e-12,
                      std::to_string(budget) + " paths: the nearest, the tail from " +
                          std::to_string(budgeted.transition * 1e3) + " ms, where the first image left out arrives");
    }

    const std::size_t taps = design.paths.front().response.left.size();
    const auto last_end = static_cast<std::size_t>(std::ceil(last_arrival)) + taps;
    const std::size_t length = last_end + static_cast<std::size_t>(TAIL_SECONDS * RATE);
    const Heard scene = heard_through_scene(designer, design, air, length);
    const Heard alone = heard_through_direct(designer, design, length);

    // the first reflection's earliest sample: the interpolation reads one sample newer than its delay
    const double first_reflection = design.paths[1].response.delay;
    const auto before = static_cast<std::size_t>(std::floor(first_reflection)) - 1;
    const auto until = [&](const std::vector<float>& x) { return x.begin() + static_cast<std::ptrdiff_t>(before); };
    const bool direct_alone = std::equal(scene.left.begin(), until(scene.left), alone.left.begin()) &&
                              std::equal(scene.right.begin(), until(scene.right), alone.right.begin());
    report.expect(direct_alone, "until the first reflection, the scene is the direct sound alone, sample for sample");

    std::vector<float> added(length);
    for (std::size_t n = 0; n < length; ++n)
        added[n] = scene.left[n] - alone.left[n];
    report.expect(energy(added, before, before + taps) > 0.0, "the first reflection then joins the direct sound");

    const double late_left = energy(scene.left, last_end, length), late_right = energy(scene.right, last_end, length);
    report.expect(late_left > 0.0 && late_right > 0.0, "after the last path has ended, the reverberation is heard");

    const bool finite = std::ranges::all_of(scene.left, [](float x) { return std::isfinite(x); }) &&
                        std::ranges::all_of(scene.right, [](float x) { return std::isfinite(x); });
    report.expect(finite, "every sample is finite");

    const Heard again = heard_through_scene(designer, design, air, length);
    report.expect(again.left == scene.left && again.right == scene.right, "two renders are the same, bit for bit");

    // three sources heard in parallel by three helpers and the audio thread: the bits of the audio thread alone
    const std::vector<SourceDesign> three{design, designer.source({{2.0, 5.0, 1.0}}, omni, listener, 64),
                                          designer.source({{6.0, 1.5, 1.5}}, omni, listener, 64)};
    RealtimeWorkers workers(3, 0.0);
    const Heard serial = heard_through_scene(designer, three, air, length);
    const Heard shared = heard_through_scene(designer, three, air, length, &workers);
    report.expect(shared.left == serial.left && shared.right == serial.right,
                  "sources heard in parallel give the bits of the audio thread alone");
    const Heard staged = heard_through_scene(designer, three, air, length, &workers, true);
    report.expect(staged.left == serial.left && staged.right == serial.right,
                  "designs staged, set by the threads that hear them: the same bits");
    return report.finish();
}
