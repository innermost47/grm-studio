// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The audio graph (session/audio_graph.hpp): the hand pan in D Kurd (session/voices/handpan_voice.hpp), its ten
// points heard in the 8 m test studio through the KEMAR, each solved on its worker. Blocks of 128 at 48 kHz, gestures
// sent at chosen samples of chosen blocks (one past the block's end: its last sample), from two threads' queues:
// strikes, and a finger laid on a field's octave antinode then lifted. What the graph plays is the engine and the room
// scene driven by hand with the same models, each gesture through the same player's hands, bit for bit, on the audio
// thread alone or with three helpers, the player knowing where each field stands (their arm's travel); the gestures
// the hands could not play are counted (three strikes in 3 ms: one at least); gestures for an instrument the graph
// does not have are ignored. A part on the song's clock (flams, a muted note, a harmonic; stopped while a finger is
// laid) sounds as its gestures sent by hand at the samples they fall on, bit for bit.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "kit/realtime_workers.hpp"
#include "kit/solver_worker.hpp"
#include "models/air_conditions.hpp"
#include "models/compiled_part.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/engine_output.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listener_head.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/gesture.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "scene/instrument_points.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "session/audio_graph.hpp"
#include "session/parts/part_playback.hpp"
#include "session/transport.hpp"
#include "session/players/handpan_performer.hpp"
#include "session/players/handpan_targets.hpp"
#include "session/voices/handpan_voice.hpp"
#include "support/identical.hpp"
#include "support/one_pan.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 200;
constexpr std::size_t PATHS = 64; // the scene's

const Pose HAND_PAN{{3.0, 3.0, 0.8}};
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0};

// where its fields stand, for its player
PlayerReach reach_of(const handpan::SoundModel& sound)
{
    return {{HandpanTargets::of(sound, HAND_PAN)}};
}

// the gestures sent before a block: (block, gesture, the thread sending it)
struct Sent
{
    int block;
    Gesture event;
    std::size_t producer = 0;
};

std::vector<Sent> sent()
{
    const auto& notes = handpan::D_KURD;
    return {{0, {0, 17, notes[0], 100}},     {2, {0, 0, notes[3], 80}},   {2, {0, 100, notes[5], 60}, 1},
            {2, {0, 40, notes[1], 90}},      {7, {0, 500, notes[8], 70}}, {7, {3, 10, notes[2], 127}},
            {40, {0, 127, notes[4], 110}},   {40, {0, 127, notes[6], 50}}, {90, {0, 64, notes[0], 0}},
            {60, {0, 30, notes[4], 0, TouchKind::rest, handpan::FieldShapes::octave_antinode()}},
            {75, {0, 5, notes[4], 0, TouchKind::lift}, 1}};
}

// the graph's ears, block after block
std::vector<float> through_graph(AudioGraph& graph, std::vector<float>& right)
{
    std::vector<float> left(static_cast<std::size_t>(BLOCK * BLOCKS));
    right.assign(left.size(), 0.0f);
    const std::vector<Sent> notes = sent();
    for (int b = 0; b < BLOCKS; ++b)
    {
        for (const Sent& s : notes)
            if (s.block == b)
                graph.play(s.event, s.producer);
        const auto at = static_cast<std::size_t>(b * BLOCK);
        graph.process(left.data() + at, right.data() + at, BLOCK);
    }
    return left;
}

// a part of flams, a muted note and a harmonic, at 240 BPM, stopped at block STOP_BLOCK (a finger still laid)
constexpr double PART_TEMPO = 240.0;
constexpr int STOP_BLOCK = 150;
CompiledPart part()
{
    using handpan::HitKind;
    handpan::Pattern pattern;
    pattern.hits = {{0, 0, 0.0, 0.0, 0.9},
                    {0, 0, 0.0, 0.0, 0.4},
                    {2, 3, 0.3, -0.2, 0.6, HandChoice::automatic, HitKind::muted, 16},
                    {4, 5, 0.0, 0.0, 0.7, HandChoice::automatic, HitKind::harmonic_octave, 2},
                    {7, 1, -0.5, 0.1, 0.8, HandChoice::left}};
    const std::vector<int> notes(handpan::D_KURD.begin(), handpan::D_KURD.end());
    return {handpan::PatternCompiler::compile(pattern, notes, 0), pattern.length_beats()};
}

// the graph's ears playing `played` on its clock, or its gestures sent by hand at their samples (a clock and a
// playback of the test's own)
std::vector<float> with_part(AudioGraph& graph, const CompiledPart& played, bool on_clock, std::vector<float>& right)
{
    std::vector<float> left(static_cast<std::size_t>(BLOCK * BLOCKS));
    right.assign(left.size(), 0.0f);
    Transport clock;
    PartPlayback playback;
    playback.set(&played, [](int, const Gesture&) {});
    Transport& asked = on_clock ? graph.transport() : clock;
    if (on_clock)
        graph.set_part(0, played);
    asked.set_tempo(PART_TEMPO);
    asked.play();
    for (int b = 0; b < BLOCKS; ++b)
    {
        if (b == STOP_BLOCK)
            asked.stop();
        if (!on_clock)
            playback.gather(clock.advance(RATE, BLOCK), BLOCK, [&](int at, const Gesture& gesture) {
                Gesture sent_now = gesture;
                sent_now.offset = at;
                graph.play(sent_now);
            });
        const auto at = static_cast<std::size_t>(b * BLOCK);
        graph.process(left.data() + at, right.data() + at, BLOCK);
    }
    return left;
}

// the same by hand: the engine's points rendered between the gestures the player plays, the scene hearing them; the
// gestures refused are counted
std::vector<float> by_hand(const SceneDesigner& designer, const handpan::SoundModel& sound,
                           const SceneDesign& design, std::vector<float>& right, std::uint64_t& refused)
{
    handpan::HandpanPlayer player;
    const PlayerHands hands;
    std::int64_t clock = 0;
    refused = 0;
    handpan::HandpanEngine engine(handpan::EngineOutput::points);
    engine.set_model(&sound);
    test::OnePan pan{engine, sound};
    const PlayerReach reach = reach_of(sound);
    const auto points = static_cast<std::size_t>(engine.channel_count());
    RoomScene scene;
    const std::size_t paths = std::min(PATHS, designer.max_paths());
    scene.prepare(RATE, designer.air(), points, paths, points * paths, designer.max_delay(), BLOCK);
    scene.set(design.room);
    for (std::size_t s = 0; s < design.sources.size(); ++s)
        scene.set(s, design.sources[s]);
    std::vector<std::vector<float>> outputs(points, std::vector<float>(BLOCK));
    std::vector<float*> at(points);
    std::vector<const float*> heard(points);
    std::vector<float> left(static_cast<std::size_t>(BLOCK * BLOCKS));
    right.assign(left.size(), 0.0f);
    const std::vector<Sent> notes = sent();
    for (int b = 0; b < BLOCKS; ++b)
    {
        std::vector<Gesture> block;
        for (const Sent& s : notes)
            if (s.block == b && s.event.instrument == 0)
            {
                Gesture e = s.event;
                e.offset = std::min(e.offset, BLOCK - 1);
                block.push_back(e);
            }
        std::stable_sort(block.begin(), block.end(),
                         [](const Gesture& x, const Gesture& y) { return x.offset < y.offset; });
        int done = 0;
        for (std::size_t e = 0; e <= block.size(); ++e)
        {
            const int until = e < block.size() ? block[e].offset : BLOCK;
            for (std::size_t p = 0; p < points; ++p)
                at[p] = outputs[p].data() + done;
            engine.render_points(at.data(), until - done);
            done = until;
            if (e >= block.size())
                continue;
            if (!player.play(block[e], 0, pan, hands, &reach, clock + done))
                ++refused;
        }
        clock += BLOCK;
        for (std::size_t p = 0; p < points; ++p)
            heard[p] = outputs[p].data();
        const auto offset = static_cast<std::size_t>(b * BLOCK);
        scene.render(heard, left.data() + offset, right.data() + offset, BLOCK);
    }
    return left;
}
} // namespace

int main()
{
    test::TestReport report("audio_graph");
    const AirConditions air;
    const ShoeboxRoom room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
    const SceneDesigner designer(head, room, air, RATE);

    HandpanVoice hand_pan;
    handpan::SolveRequest instrument;
    instrument.settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    instrument.sample_rate = RATE;
    hand_pan.request(instrument);
    hand_pan.wait_idle();
    const std::shared_ptr<const handpan::HandpanModel> model = hand_pan.model();
    report.expect(model != nullptr && hand_pan.points().size() == handpan::D_KURD.size() + 1,
                  "the hand pan solved, ten points");

    SceneSolver solver(HeadFiles(GRMS_SADIE2_DIR));
    AudioGraph::SceneWorker scene(solver);
    SceneRequest request{room, air, ListenerHead::kemar, RATE, LISTENER, {}, PATHS, std::nullopt};
    InstrumentPoints::place({HAND_PAN, hand_pan.points()}, request.sources);
    scene.request(request);
    scene.wait_idle();
    const std::shared_ptr<const SceneDesign> design = scene.shown_model();
    report.expect(design != nullptr && design->sources.size() == request.sources.size(), "the scene designed");
    if (model == nullptr || design == nullptr)
        return report.finish();

    std::vector<float> right_by_hand;
    std::uint64_t refused_by_hand = 0;
    const std::vector<float> left_by_hand = by_hand(designer, model->sound(), *design, right_by_hand, refused_by_hand);

    for (const std::size_t helpers : {std::size_t{0}, std::size_t{3}})
    {
        HandpanVoice voice;
        voice.request(instrument);
        voice.wait_idle();
        HandpanPerformer player({0}, {&voice}, PlayerHands{}); // their hands and the graph's clock from the start
        player.set_reach(reach_of(model->sound()));
        RealtimeWorkers workers(helpers, 0.0);
        AudioGraph graph;
        graph.prepare(designer, {&voice}, {&player}, scene, PATHS, BLOCK, helpers > 0 ? &workers : nullptr);
        std::vector<float> right;
        const std::vector<float> left = through_graph(graph, right);
        test::Identical same;
        for (std::size_t n = 0; n < left.size(); ++n)
        {
            same.compare(left[n], left_by_hand[n]);
            same.compare(right[n], right_by_hand[n]);
        }
        same.expect(report, helpers == 0 ? "the graph = the engine and the scene by hand, bit for bit"
                                         : "the same with three helpers");
        if (helpers == 0)
        {
            float peak = 0.0f;
            for (const float x : left)
                peak = std::max(peak, std::fabs(x));
            report.expect(peak > 0.0f, "the hand pan heard");
            const float radiated = graph.radiated(0);
            report.expect(radiated > 0.0f && graph.radiated(0) == 0.0f && graph.radiated(5) == 0.0f,
                          "the loudest it radiated, kept until asked; nothing for an instrument it does not have");
        }
        const std::uint64_t refused = player.refused();
        report.expect(refused == refused_by_hand && refused >= 1 && player.refused() == 0,
                      "the gestures two hands could not play, counted as by hand, until asked");
    }

    // a part on the graph's clock = its gestures sent by hand at their samples
    std::vector<std::vector<float>> ears;
    for (const bool on_clock : {true, false})
    {
        HandpanVoice voice;
        voice.request(instrument);
        voice.wait_idle();
        HandpanPerformer player({0}, {&voice}, PlayerHands{});
        player.set_reach(reach_of(model->sound()));
        AudioGraph graph;
        graph.prepare(designer, {&voice}, {&player}, scene, PATHS, BLOCK);
        std::vector<float> right;
        ears.push_back(with_part(graph, part(), on_clock, right));
        ears.push_back(right);
    }
    test::Identical played;
    float loudest = 0.0f;
    for (std::size_t n = 0; n < ears[0].size(); ++n)
    {
        played.compare(ears[0][n], ears[2][n]);
        played.compare(ears[1][n], ears[3][n]);
        loudest = std::max(loudest, std::fabs(ears[0][n]));
    }
    report.expect(loudest > 0.0f, "the part heard");
    played.expect(report, "a part on the clock = its gestures sent at their samples, stopped with a finger laid");
    return report.finish();
}
