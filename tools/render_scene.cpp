// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A listening render, not a test: the hand pan in D Kurd (its default settings) played in the 8 m test studio
// (tests/support/test_rooms.hpp), heard through the KEMAR of SADIE II (Anthony's choice), every image kept up to the
// mixing time. The scale climbs, then a motif plays with varied velocities. Three scenes
// (scene/moving_scene_render.hpp): from the audience 1.5 m away, facing the player; the hand pan going round a
// listener seated mid-room, 1.5 m away, its player facing them; the listener in the audience turning their head left
// and right. The hand pan radiates from each field and from the Gu (instruments/handpan/shell_layout.hpp), each point
// omnidirectional (the multipoles of the modes are in their levels, not yet in their directions); each output is its
// pressure at 1 m, the scene's reference distance (constants/scene.hpp). A fourth render, from the audience, plays
// the whole instrument from its middle, as before (for comparison). Writes
// renders/studio-8m_kemar[_orbit|_head-turn|_one-point].wav at the repository root (ignored by git): 32-bit float,
// 1 Pa at full scale (constants/handpan/sound.hpp), not normalised.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "constants/angles.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "kit/offline_renderer.hpp"
#include "kit/wav_writer.hpp"
#include "models/air_conditions.hpp"
#include "models/audio_buffer.hpp"
#include "models/handpan/settings.hpp"
#include "models/handpan/timed_touch.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/shoebox_room.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/moving_scene_render.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double RING_SECONDS = 3.0; // after the last strike: the hand pan and the room fade
constexpr double SCALE_STEP = 0.4;   // s between the scale's notes
constexpr int SCALE_VELOCITY = 80;
constexpr double MOTIF_START = 4.2; // s
constexpr double BEAT = 0.3;        // s
constexpr int MOTIF_BARS = 3;
constexpr double BAR_BEATS = 8.0;

const Pose SOURCE{{3.0, 3.0, 0.8}};          // the hand pan on the player's lap, the player facing the listener
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0}; // seated, 1.5 m in front of it, facing it

// the hand pan going round a listener seated mid-room, from in front of them toward their left
const Pose ORBIT_LISTENER{{4.0, 3.0, 1.2}};
constexpr double ORBIT_RADIUS = 1.5;  // m
constexpr double ORBIT_SECONDS = 8.0; // a turn: about 1.2 m/s

// the listener looking left and right of the hand pan
constexpr double HEAD_TURN_DEGREES = 90.0;
constexpr double HEAD_TURN_SECONDS = 6.0; // back and forth

struct MotifStep
{
    double beat;
    std::size_t field; // in the scale, the ding first
    int velocity;
};

// one bar: the ding on the down beats, the fields answering softer around it
constexpr std::array<MotifStep, 12> MOTIF{{{0.0, 0, 110},
                                           {1.0, 4, 70},
                                           {1.5, 5, 60},
                                           {2.0, 6, 85},
                                           {3.0, 5, 55},
                                           {3.5, 4, 65},
                                           {4.0, 0, 100},
                                           {5.0, 3, 75},
                                           {5.5, 2, 60},
                                           {6.0, 1, 80},
                                           {7.0, 2, 50},
                                           {7.5, 3, 70}}};

std::vector<handpan::TimedTouch> performance()
{
    const auto& notes = handpan::D_KURD;
    std::vector<handpan::TimedTouch> touches;
    for (std::size_t i = 0; i < notes.size(); ++i)
        touches.push_back({SCALE_STEP * static_cast<double>(i), notes[i], SCALE_VELOCITY});
    for (int bar = 0; bar < MOTIF_BARS; ++bar)
        for (const MotifStep& step : MOTIF)
            touches.push_back({MOTIF_START + (bar * BAR_BEATS + step.beat) * BEAT, notes[step.field], step.velocity});
    const double end = MOTIF_START + MOTIF_BARS * BAR_BEATS * BEAT;
    touches.push_back({end, notes[0], 105});
    touches.push_back({end, notes.back(), 70});
    return touches;
}

// the hand pan played from each of its points, or from its middle alone
struct HandPan
{
    InstrumentPlacement points, middle;
    AudioBuffer from_points, from_middle;
};

HandPan hand_pan(const std::vector<handpan::TimedTouch>& touches)
{
    handpan::Settings settings;
    settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    const handpan::HandpanModel model = handpan::HandpanInstrument::solve(settings, RATE);
    const double seconds = touches.back().time + RING_SECONDS;
    const auto omni = std::make_shared<const Omnidirectional>();
    HandPan played;
    for (const Pose& point : handpan::ShellLayout::points(model.sound()))
        played.points.points.push_back({point, omni});
    played.middle.points.push_back({{}, omni});
    handpan::HandpanEngine spread(handpan::EngineOutput::points), whole(handpan::EngineOutput::mono);
    spread.set_model(&model.sound());
    whole.set_model(&model.sound());
    played.from_points = OfflineRenderer::render(spread, touches, spread.channel_count(), RATE, seconds);
    played.from_middle = OfflineRenderer::render(whole, touches, 1, RATE, seconds);
    return played;
}

void write(const char* name, const AudioBuffer& out)
{
    const std::filesystem::path path =
        std::filesystem::path(GRMS_RENDERS_DIR) / ("studio-8m_kemar" + std::string(name) + ".wav");
    WavWriter::write(path, out);
    float peak = 0.0f;
    for (const std::vector<float>& channel : out.channels)
        for (const float x : channel)
            peak = std::max(peak, std::fabs(x));
    std::printf("%s: peak %.1f dBFS\n", path.generic_string().c_str(), 20.0 * std::log10(peak));
}
} // namespace

int main()
{
    try
    {
        std::filesystem::create_directories(GRMS_RENDERS_DIR);
        const HandPan played = hand_pan(performance());
        const AirConditions air;
        const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
        const ShoeboxRoom room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
        const SceneDesigner designer(head, room, air, RATE);
        const auto heard = [&](const MovingSceneRender::Motion& motion) {
            return MovingSceneRender::render(designer, played.points, played.from_points, motion,
                                             SceneDesigner::EVERY_IMAGE);
        };
        const MovingSceneRender::Motion still = [](double, Pose& from, Pose& to) {
            from = SOURCE;
            to = LISTENER;
        };
        write("", heard(still));
        write("_orbit", heard([](double t, Pose& from, Pose& to) {
            const double angle = 2.0 * std::numbers::pi * t / ORBIT_SECONDS;
            to = ORBIT_LISTENER;
            from = {{to.position.x + ORBIT_RADIUS * std::cos(angle), to.position.y + ORBIT_RADIUS * std::sin(angle),
                     SOURCE.position.z},
                    angle / angles::RADIANS_PER_DEGREE + 180.0}; // the player facing the listener
        }));
        write("_head-turn", heard([&still](double t, Pose& from, Pose& to) {
            still(t, from, to);
            to.yaw += HEAD_TURN_DEGREES * std::sin(2.0 * std::numbers::pi * t / HEAD_TURN_SECONDS);
        }));
        write("_one-point", MovingSceneRender::render(designer, played.middle, played.from_middle, still,
                                                      SceneDesigner::EVERY_IMAGE));
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "render_scene: %s\n", e.what());
        return 1;
    }
}
