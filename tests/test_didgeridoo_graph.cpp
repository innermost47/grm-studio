// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo in the audio graph (session/voices/didgeridoo_voice.hpp, session/players/didgeridoo_performer.hpp):
// the calibration bore solved on its worker, its two points heard in the 8 m test studio through the KEMAR, its
// player reading a part of one bar (the drone, a pause on its third beat) along the song's clock, the section played
// twice and looped, at 120 BPM, the clock stopped at last. What the graph plays is the engine and the room scene driven
// by hand with the same model, what the player does set every CONTROL_SAMPLES samples from the clock's beat, bit for
// bit. A gesture reaches no mouth: refused.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "constants/didgeridoo/player.hpp"
#include "constants/transport.hpp"
#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "models/air_conditions.hpp"
#include "models/clock_block.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/didgeridoo/playing.hpp"
#include "models/gesture.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_body.hpp"
#include "models/listener_head.hpp"
#include "models/part_schedule.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "scene/instrument_points.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room/room_finishes.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "session/audio_graph.hpp"
#include "session/players/didgeridoo_performer.hpp"
#include "session/transport.hpp"
#include "session/voices/didgeridoo_voice.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 1200; // 3.2 s: the section twice, looped, then stopped
constexpr int STOP_BLOCK = 1100;
constexpr double TEMPO = 120.0;
constexpr std::size_t PATHS = 64;

// at the lips of a seated player, the bore down to the floor, facing the listener
const Pose LIPS{{2.0, 3.0, 1.1}, 0.0, -48.0};
const Pose LISTENER{{5.0, 3.0, 1.2}, 180.0};

// one bar of 4/4: the drone, the breath stopped over its third beat
didgeridoo::DidgeridooBody body()
{
    didgeridoo::DidgeridooBody made;
    didgeridoo::DidgeridooPart part = didgeridoo::DidgeridooLanes::blank("Drone", {4, 4}, 1);
    std::vector<double>& breath = part.lanes.knots[didgeridoo::DidgeridooLanes::breath];
    const std::size_t beat = breath.size() / 4;
    std::fill(breath.begin() + static_cast<std::ptrdiff_t>(2 * beat),
              breath.begin() + static_cast<std::ptrdiff_t>(3 * beat), 0.0);
    made.parts.push_back(part);
    return made;
}

// the section of one bar played twice, looped
const PartSchedule SCHEDULE{{{0.0, 4.0, 0}, {4.0, 8.0, 0}}, 8.0, true};

// the graph's ears, its clock playing and stopped at STOP_BLOCK
std::vector<float> through_graph(AudioGraph& graph, std::vector<float>& right)
{
    std::vector<float> left(static_cast<std::size_t>(BLOCK * BLOCKS));
    right.assign(left.size(), 0.0f);
    graph.transport().set_tempo(TEMPO);
    graph.transport().play();
    for (int b = 0; b < BLOCKS; ++b)
    {
        if (b == STOP_BLOCK)
            graph.transport().stop();
        const auto at = static_cast<std::size_t>(b * BLOCK);
        graph.process(left.data() + at, right.data() + at, BLOCK);
    }
    return left;
}

// the same by hand: a clock of the test's own, what the part means at its beat every CONTROL_SAMPLES samples, the
// engine's points heard by the scene
std::vector<float> by_hand(const SceneDesigner& designer, const didgeridoo::DidgeridooModel& model,
                           const SceneDesign& design, std::vector<float>& right)
{
    using didgeridoo::CONTROL_SAMPLES;
    didgeridoo::DidgeridooEngine engine(DidgeridooVoice::tongues(), didgeridoo::SOLVED_LIPS, RATE);
    engine.set_model(&model);
    const didgeridoo::PartPerformance performance(body().parts.front(),
                                                  didgeridoo::PartPerformance::tuning(model, didgeridoo::SOLVED_LIPS));
    Transport clock;
    clock.set_tempo(TEMPO);
    clock.play();
    RoomScene scene;
    const std::size_t paths = std::min(PATHS, designer.max_paths());
    constexpr std::size_t POINTS = didgeridoo::DidgeridooLayout::POINTS;
    scene.prepare(RATE, designer.air(), POINTS, paths, POINTS * paths, designer.max_delay(), BLOCK);
    scene.set(design.room);
    for (std::size_t s = 0; s < design.sources.size(); ++s)
        scene.set(s, design.sources[s]);
    std::vector<std::vector<float>> outputs(POINTS, std::vector<float>(BLOCK));
    std::vector<float> left(static_cast<std::size_t>(BLOCK * BLOCKS));
    right.assign(left.size(), 0.0f);
    for (int b = 0; b < BLOCKS; ++b)
    {
        if (b == STOP_BLOCK)
            clock.stop();
        const ClockBlock block = clock.advance(RATE, BLOCK);
        for (int done = 0; done < BLOCK; done += CONTROL_SAMPLES)
        {
            didgeridoo::Playing playing;
            if (block.playing)
            {
                const double beat =
                    std::fmod(block.start_beat + static_cast<double>(done) * block.beats_per_sample, 8.0);
                playing = performance.at(beat - (beat >= 4.0 ? 4.0 : 0.0), transport::SECONDS_PER_MINUTE / TEMPO);
            }
            engine.play(playing);
            float* at[POINTS] = {outputs[0].data() + done, outputs[1].data() + done};
            engine.render_points(at, std::min(CONTROL_SAMPLES, BLOCK - done));
        }
        const float* heard[POINTS] = {outputs[0].data(), outputs[1].data()};
        const auto offset = static_cast<std::size_t>(b * BLOCK);
        scene.render(heard, left.data() + offset, right.data() + offset, BLOCK);
    }
    return left;
}
} // namespace

int main()
{
    test::TestReport report("didgeridoo_graph");
    const AirConditions air;
    const ShoeboxRoom room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
    const SceneDesigner designer(head, room, air, RATE);

    const didgeridoo::DidgeridooBody didgeridoo = body();
    DidgeridooVoice voice(RATE, air);
    voice.request({didgeridoo.design, didgeridoo.wall, didgeridoo.tree, air});
    voice.wait_idle();
    const std::shared_ptr<const didgeridoo::DidgeridooModel> model = voice.model();
    report.expect(voice.solved() && model != nullptr && voice.points().size() == 2, "the bore solved, two points");
    if (model == nullptr)
        return report.finish();

    SceneSolver solver(HeadFiles(GRMS_SADIE2_DIR));
    AudioGraph::SceneWorker scene(solver);
    SceneRequest request{room, air, ListenerHead::kemar, RATE, LISTENER, {}, PATHS, std::nullopt};
    InstrumentPoints::place({LIPS, voice.points()}, request.sources);
    scene.request(request);
    scene.wait_idle();
    const std::shared_ptr<const SceneDesign> design = scene.shown_model();
    report.expect(design != nullptr && design->sources.size() == 2, "the scene designed");
    if (design == nullptr)
        return report.finish();

    std::vector<float> right_by_hand;
    const std::vector<float> left_by_hand = by_hand(designer, *model, *design, right_by_hand);

    DidgeridooPerformer player(0, &voice);
    player.set_song(0, InstrumentBody{didgeridoo}, SCHEDULE);
    AudioGraph graph;
    graph.prepare(designer, {&voice}, {&player}, scene, PATHS, BLOCK);
    graph.play({0, 10, 40, 100});
    std::vector<float> right;
    const std::vector<float> left = through_graph(graph, right);

    test::Identical same;
    float loudest = 0.0f;
    for (std::size_t n = 0; n < left.size(); ++n)
    {
        same.compare(left[n], left_by_hand[n]);
        same.compare(right[n], right_by_hand[n]);
        loudest = std::max(loudest, std::fabs(left[n]));
    }
    report.expect(loudest > 0.0f, "the didgeridoo heard");
    same.expect(report, "the graph = the engine and the scene by hand, the part read along the clock, bit for bit");
    report.expect(player.refused() == 1 && player.refused() == 0, "a gesture reaches no mouth: refused, counted once");
    return report.finish();
}
