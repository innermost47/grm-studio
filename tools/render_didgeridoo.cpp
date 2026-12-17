// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A listening render, not a test: the calibrated player (instruments/didgeridoo/didgeridoo_loop.hpp) plays a
// part written with the studio's profiles (tools/didgeridoo_song.hpp) on four bores: a 38 mm PVC pipe 1.2 m long
// [SP08], the calibration bore smooth, the same eaten by termites (instruments/didgeridoo/termite_bore.hpp, tree 1),
// and a 2 m bass eaten too (45 mm flaring to 110 mm over its last 60 cm, tree 2).
// What is heard is the pressure a metre from the open end and a metre from the player's nose, as the engine plays them
// (instruments/didgeridoo/didgeridoo_engine.hpp), the bores solved as the studio solves them
// (instruments/didgeridoo/didgeridoo_solver.hpp), dry; and the performance again in the 8 m test studio
// (tests/support/test_rooms.hpp), the player seated on a chair, the didgeridoo at their lips down to the floor as the
// studio installs it (session/players/stand_installer.hpp), a seated listener 1.5 m beyond its open end facing it,
// heard through the KEMAR of SADIE II, every image kept. Each file is scaled to -1 dBFS at its peak, which is printed.
// Writes renders/didgeridoo_<bore>_performance.wav (mono) and didgeridoo_<bore>_studio-8m_kemar.wav (binaural) at
// the repository root (ignored by git): 32-bit float, 48 kHz. With --dry, the performances alone.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/didgeridoo_solver.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/wav_writer.hpp"
#include "didgeridoo_song.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/room_finish.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/moving_scene_render.hpp"
#include "scene/room/room_finishes.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_rooms.hpp"
#include "models/air_conditions.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/instrument_body.hpp"
#include "models/player.hpp"
#include "session/players/stand_installer.hpp"
#include "models/audio_buffer.hpp"

namespace
{
using namespace grms;
using namespace grms::didgeridoo;

constexpr double SAMPLE_RATE = 48000.0;
constexpr double PEAK = 0.891;    // -1 dBFS
const Pose PLAYER{{1.5, 3.0, 0.0}};     // the back of their chair, facing along x
constexpr double LISTENER_AWAY = 1.5;   // m beyond the open end
constexpr double LISTENER_EARS = 1.2;   // m, seated

// the didgeridoo of a bore `length` m long at the lips of the seated player
Pose installed(double length)
{
    Player player;
    player.place = PLAYER;
    DidgeridooBody body;
    body.design.length = length;
    return StandInstaller::install(player, InstrumentBody{body}, 0).pose;
}

// the listener facing it, beyond its open end
Pose listener_of(const Pose& lips, double length)
{
    const double run = length * std::cos(lips.pitch * std::numbers::pi / 180.0);
    return {{lips.position.x + run + LISTENER_AWAY, lips.position.y, LISTENER_EARS}, 180.0};
}

void write(const std::string& name, AudioBuffer buffer)
{
    float peak = 0.0f;
    for (const std::vector<float>& channel : buffer.channels)
        for (const float s : channel)
            peak = std::max(peak, std::fabs(s));
    for (std::vector<float>& channel : buffer.channels)
        for (float& s : channel)
            s *= static_cast<float>(PEAK) / peak;
    const std::filesystem::path path = std::filesystem::path(GRMS_RENDERS_DIR) / name;
    std::filesystem::create_directories(path.parent_path());
    WavWriter::write(path, buffer);
    std::printf("%s: peak %.2f Pa\n", path.generic_string().c_str(), peak);
}

// the pressure a metre from each point the player sounds from: the open end, then the nose
AudioBuffer play(DidgeridooEngine& engine, const PartPerformance& performance)
{
    using tools::DidgeridooSong;
    const auto frames = static_cast<std::size_t>(DidgeridooSong::LENGTH * SAMPLE_RATE);
    std::vector<float> open_end(frames), nostrils(frames);
    for (std::size_t i = 0; i < frames; i += CONTROL_SAMPLES)
    {
        const double beat = static_cast<double>(i) / SAMPLE_RATE / DidgeridooSong::SECONDS_PER_BEAT;
        engine.play(performance.at(beat, DidgeridooSong::SECONDS_PER_BEAT));
        float* points[] = {open_end.data() + i, nostrils.data() + i};
        engine.render_points(points, static_cast<int>(std::min<std::size_t>(CONTROL_SAMPLES, frames - i)));
    }
    return {{std::move(open_end), std::move(nostrils)}, SAMPLE_RATE};
}

// a bore the performance is played on, and the name of its files
struct Bore
{
    const char* name;
    BoreRequest request;
};

// both points heard together, a metre from each
AudioBuffer together(const AudioBuffer& points)
{
    std::vector<float> sum(points.channels[0]);
    for (std::size_t i = 0; i < sum.size(); ++i)
        sum[i] += points.channels[1][i];
    return {{std::move(sum)}, points.sample_rate};
}
} // namespace

int main(int argc, char** argv)
{
    // --dry: the instruments alone, the room left out (a quicker listen)
    const bool dry = argc > 1 && std::string_view(argv[1]) == "--dry";
    const auto tongues =
        std::make_shared<const TongueModes>(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    const Bore bores[] = {
        {"pvc", {{PVC_LENGTH, 0.038, 0.038, 1.0}}},
        {"smooth", {}},
        {"termite", {{}, BoreWall::termite, 1}},
        {"termite-bass", {{2.0, 0.045, 0.110, 0.7}, BoreWall::termite, 2}},
    };
    // the designer keeps the head it is given: both live as long as the renders
    std::unique_ptr<const HrirSet> head;
    std::unique_ptr<SceneDesigner> designer;
    if (!dry)
    {
        head = std::make_unique<const HrirSet>(
            SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, SAMPLE_RATE)));
        designer = std::make_unique<SceneDesigner>(
            *head, RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio), AirConditions{}, SAMPLE_RATE);
    }
    DidgeridooSolver solver;
    const DidgeridooPart song = tools::DidgeridooSong::part();
    for (const Bore& bore : bores)
    {
        const DidgeridooModel model = solver.solve(bore.request, nullptr);
        std::printf("%s: first mode %.1f Hz, second %.2f times higher\n", bore.name,
                    DidgeridooLoop::first_mode(model.bore), DidgeridooLoop::second_to_first(model.bore));
        DidgeridooEngine engine(tongues, SOLVED_LIPS, SAMPLE_RATE);
        engine.set_model(&model);
        const PartPerformance played(song, PartPerformance::tuning(model, SOLVED_LIPS));
        const AudioBuffer performance = play(engine, played);
        const std::string name = std::string("didgeridoo_") + bore.name;
        write(name + "_performance.wav", together(performance));
        if (dry)
            continue;
        InstrumentPlacement points;
        const auto omnidirectional = std::make_shared<const Omnidirectional>();
        for (const Pose& point : DidgeridooLayout::points(model.length))
            points.points.push_back({point, omnidirectional});
        const Pose lips = installed(model.length), listener = listener_of(lips, model.length);
        write(name + "_studio-8m_kemar.wav", MovingSceneRender::render(
                                                 *designer, points, performance,
                                                 [&](double, Pose& from, Pose& to) {
                                                     from = lips;
                                                     to = listener;
                                                 },
                                                 SceneDesigner::EVERY_IMAGE));
    }
    return 0;
}
