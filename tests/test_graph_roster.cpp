// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The audio graph's roster changed while it plays (session/audio_graph.hpp; Anthony, 16/12/2026: an instrument added
// or taken away while the room sounds), with instruments and players that only count what they are asked: an
// instrument taken away is no longer played, its source gives its paths back at once, and nothing designed for it
// reaches the instrument that takes its place and source (neither its scene's design nor its part); the player who
// leaves lets go of every finger; the roster taken is told; a roster asking for more places than prepared is refused.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

#include "models/compiled_part.hpp"
#include "models/graph_roster.hpp"
#include "models/scene_request.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room/room_finishes.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "session/audio_graph.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr std::size_t PATHS = 64;

// one point, a constant sound, its blocks counted
class CountingVoice final : public InstrumentVoice
{
public:
    std::vector<SourcePlacement> points() const override { return {{{}, std::make_shared<Omnidirectional>()}}; }
    int max_points() const override { return 1; }
    int update() override { return 1; }
    void render(float* const* points, int count) override
    {
        ++rendered;
        for (int n = 0; n < count; ++n)
            points[0][n] += 0.1f;
    }
    void silence() override {}

    int rendered = 0;
};

// plays nothing, counts what it is asked
class CountingPlayer final : public InstrumentPlayer
{
public:
    explicit CountingPlayer(std::vector<std::size_t> instruments) : instruments_(std::move(instruments)) {}
    const std::vector<std::size_t>& instruments() const override { return instruments_; }
    void update() override {}
    void play(const Gesture&, std::optional<std::size_t>, std::int64_t) override { ++played; }
    void let_go(std::int64_t) override { ++let_go_count; }
    std::optional<std::int64_t> next_due() const override { return std::nullopt; }
    void run_due(std::int64_t) override {}
    std::uint64_t refused() override { return 0; }

    int played = 0, let_go_count = 0;

private:
    std::vector<std::size_t> instruments_;
};

GraphRoster one(CountingVoice& voice, CountingPlayer& player)
{
    GraphRoster roster;
    GraphRoster::Instrument instrument;
    instrument.voice = &voice;
    instrument.place = 0;
    instrument.sources = {0};
    instrument.player = 0;
    roster.instruments = {instrument};
    roster.voices = {&voice};
    roster.players = {&player};
    return roster;
}

void play(AudioGraph& graph, int blocks)
{
    std::vector<float> left(BLOCK), right(BLOCK);
    for (int b = 0; b < blocks; ++b)
        graph.process(left.data(), right.data(), BLOCK);
}

// the scene of `graph`'s last roster: one source at source 0, designed
void design(AudioGraph& graph, AudioGraph::SceneWorker& scene, const ShoeboxRoom& room, CountingVoice& voice)
{
    SceneRequest request{room, {}, ListenerHead::kemar, RATE, {{4.5, 3.0, 1.2}, 180.0}, {}, PATHS, std::nullopt};
    request.sources = {{{{3.0, 3.0, 0.8}}, voice.points()[0].directivity}};
    request.places = {0};
    request.roster = graph.posted();
    scene.request(request);
    scene.wait_idle();
}
} // namespace

int main()
{
    test::TestReport report("graph_roster");
    const ShoeboxRoom room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
    const SceneDesigner designer(head, room, AirConditions{}, RATE);
    SceneSolver solver(HeadFiles(GRMS_SADIE2_DIR));
    AudioGraph::SceneWorker scene(solver);
    AudioGraph graph;
    graph.prepare(designer, 2, 2, scene, PATHS, BLOCK);

    CountingVoice first, second;
    CountingPlayer leaving({0}), coming({0});
    graph.set_roster(one(first, leaving));
    design(graph, scene, room, first);
    CompiledPart strikes; // a strike on every beat, made for the first instrument
    strikes.gestures = {{0.0, 0.0, Gesture{0, 0, 62, 100}}};
    strikes.length_beats = 1.0;
    graph.set_part(0, strikes);
    graph.transport().play();
    play(graph, 200); // half a second: a beat at 90 BPM at least
    report.expect(first.rendered == 200 && leaving.played > 0 && graph.paths_playing() > 0 && graph.roster_taken() == 1,
                  "the first roster played: its instrument heard along its paths, its part struck");

    graph.set_roster(one(second, coming)); // the same place and source, another instrument and player
    const int rendered_before = first.rendered;
    play(graph, 1);
    report.expect(graph.roster_taken() == 2 && first.rendered == rendered_before && second.rendered == 1 &&
                      leaving.let_go_count == 1 && graph.paths_playing() == 0,
                  "an instrument taken away no longer played, its source's paths given back at once, its player "
                  "letting go");
    play(graph, 200);
    report.expect(coming.played == 0 && graph.paths_playing() == 0,
                  "neither the part nor the scene made for it reaches the instrument that took its place");
    design(graph, scene, room, second);
    graph.set_part(0, strikes);
    play(graph, 200);
    report.expect(coming.played > 0 && graph.paths_playing() > 0, "what is made for the new one reaches it");

    GraphRoster too_many = one(second, coming);
    too_many.instruments[0].place = 2;
    bool refused = false;
    try
    {
        graph.set_roster(too_many);
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a roster asking for a place the graph was not prepared for refused");
    return report.finish();
}
