// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A listening render, not a test: the hand pan in D Kurd (its default settings) played in the 8 m test studio
// (tests/support/test_rooms.hpp), heard from the audience 1.5 m away, facing it, through each head of SADIE II.
// The scale climbs, then a motif plays with varied velocities. The hand pan radiates as an omnidirectional source
// (its directivity is not modelled yet); its mono output is its pressure at 1 m, the scene's reference distance
// (constants/scene.hpp). Writes renders/studio-8m_<head>.wav at the repository root (ignored by git): 32-bit float,
// 1 Pa at full scale (constants/handpan/sound.hpp), not normalised.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <string>
#include <vector>

#include "constants/audio.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "kit/offline_renderer.hpp"
#include "kit/wav_writer.hpp"
#include "models/air_conditions.hpp"
#include "models/audio_buffer.hpp"
#include "models/handpan/settings.hpp"
#include "models/handpan/timed_touch.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/source_design.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/room_scene.hpp"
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

const Pose SOURCE{{3.0, 3.0, 0.8}};          // the hand pan on the player's lap
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0}; // seated, 1.5 m in front of it, facing it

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

std::vector<float> hand_pan(const std::vector<handpan::TimedTouch>& touches)
{
    handpan::Settings settings;
    settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    const handpan::HandpanModel model = handpan::HandpanInstrument::solve(settings, RATE);
    handpan::HandpanEngine engine(1);
    engine.set_model(&model.sound());
    const double seconds = touches.back().time + RING_SECONDS;
    return OfflineRenderer::render(engine, touches, 1, RATE, seconds).channels.front();
}

void render(ListenerHead which, const char* name, const std::vector<float>& source, const AirConditions& air)
{
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(which, RATE));
    const SceneDesigner designer(head, test::finished(test::TEST_ROOM_SIZES[1], test::Finish::studio), air, RATE);
    const Omnidirectional omni;
    const SourceDesign design = designer.source(SOURCE, omni, LISTENER, SceneDesigner::EVERY_IMAGE);

    RoomScene scene;
    scene.prepare(RATE, air, 1, design.paths.size(), designer.max_delay(), audio::OFFLINE_BLOCK_FRAMES);
    scene.set(designer.room());
    scene.set(0, design);
    AudioBuffer out;
    out.sample_rate = RATE;
    out.channels.assign(2, std::vector<float>(source.size(), 0.0f));
    const float* sources[] = {source.data()};
    scene.render(sources, out.channels[0].data(), out.channels[1].data(), static_cast<int>(source.size()));

    const std::filesystem::path path =
        std::filesystem::path(GRMS_RENDERS_DIR) / ("studio-8m_" + std::string(name) + ".wav");
    WavWriter::write(path, out);
    float peak = 0.0f;
    for (const std::vector<float>& channel : out.channels)
        for (const float x : channel)
            peak = std::max(peak, std::fabs(x));
    std::printf("%s: %zu paths, mixing time %.1f ms, peak %.1f dBFS\n", path.generic_string().c_str(),
                design.paths.size(), designer.mixing_time() * 1e3, 20.0 * std::log10(peak));
}
} // namespace

int main()
{
    try
    {
        std::filesystem::create_directories(GRMS_RENDERS_DIR);
        const std::vector<float> source = hand_pan(performance());
        const AirConditions air;
        render(ListenerHead::ku100, "ku100", source, air);
        render(ListenerHead::kemar, "kemar", source, air);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "render_scene: %s\n", e.what());
        return 1;
    }
}
