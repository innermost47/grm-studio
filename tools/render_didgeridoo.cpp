// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A listening render, not a test: the calibrated player (instruments/didgeridoo/didgeridoo_loop.hpp) plays a
// performance (tools/didgeridoo_score.hpp) on four bores: a 38 mm PVC pipe 1.2 m long [SP08], the calibration bore
// smooth, the same eaten by termites (instruments/didgeridoo/termite_bore.hpp, tree 1), and a 2 m bass eaten too
// (45 mm flaring to 110 mm over its last 60 cm, tree 2).
// What is heard is the pressure a metre from the open end and a metre from the player's nose (the breath drawn in,
// instruments/didgeridoo/nose_breath.hpp), each volume acceleration radiated as a monopole, p = rho / (4 pi r) dU/dt,
// dry; and the performance again in the 8 m test studio (tests/support/test_rooms.hpp), the open end resting on the
// floor 1.5 m in front of a seated listener, the player sitting on the floor behind the mouth end, heard through the
// KEMAR of SADIE II, every image kept. Each file is scaled to -1 dBFS at its peak, which is printed.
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
#include "didgeridoo_score.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/didgeridoo_loop.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/nose_breath.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/termite_bore.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/wav_writer.hpp"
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
#include "models/audio_buffer.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"

namespace
{
using namespace grms;
using namespace grms::didgeridoo;

constexpr double SAMPLE_RATE = 48000.0;
constexpr int CONTROL = 16;       // samples between two looks at the score (a third of a millisecond)
constexpr double DISTANCE = 1.0;  // m
constexpr double PEAK = 0.891;    // -1 dBFS
const Pose OPEN_END{{3.0, 3.0, 0.1}};        // resting on the floor
// the player's nose from the open end: the mouth end 0.4 m higher (sitting on the floor), along the bore's length,
// the nose 4 cm above the lips (choices)
constexpr double MOUTH_RISE = 0.4, NOSE_ABOVE_LIPS = 0.04; // m
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0}; // seated, 1.5 m in front of it, facing it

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
template <class Score>
AudioBuffer play(DidgeridooLoop& loop, const Score& score, double length)
{
    const double density = AirDensity::of(AirConditions{});
    const double radiated = density / (4.0 * std::numbers::pi * DISTANCE);
    NoseBreath nose(SAMPLE_RATE);
    const auto frames = static_cast<std::size_t>(length * SAMPLE_RATE);
    std::vector<float> open_end(frames), nostrils(frames);
    bool breathing_in = false;
    for (std::size_t i = 0; i < frames; ++i)
    {
        if (i % CONTROL == 0)
        {
            const Playing playing = score(static_cast<double>(i) / SAMPLE_RATE);
            breathing_in = playing.cheeks;
            loop.play(playing);
        }
        open_end[i] = static_cast<float>(radiated * loop.step());
        nostrils[i] = static_cast<float>(radiated * nose.step(loop.flow(), breathing_in));
    }
    return {{std::move(open_end), std::move(nostrils)}, SAMPLE_RATE};
}

// a bore the performance is played on, and the name of its files
struct Bore
{
    const char* name;
    BoreProfile profile;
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
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    const BoreDesign pipe{PVC_LENGTH, 0.038, 0.038, 1.0};
    const BoreDesign bass{2.0, 0.045, 0.110, 0.7};
    const Bore bores[] = {
        {"pvc", BoreDesigner::profile(pipe)},
        {"smooth", BoreDesigner::profile({})},
        {"termite", TermiteBore::of({}, 1)},
        {"termite-bass", TermiteBore::of(bass, 2)},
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
    for (const Bore& bore : bores)
    {
        const BoreResponse response = BoreModes::of(BoreImpedance(bore.profile), BAND_LOW, BAND_HIGH);
        const double drone = DidgeridooLoop::first_mode(response) * PLAYING_ABOVE_RESONANCE;
        std::printf("%s: first mode %.1f Hz, second %.2f times higher\n", bore.name,
                    DidgeridooLoop::first_mode(response),
                    response.input.poles[1].imag() / response.input.poles[0].imag());
        DidgeridooLoop loop(response, tongues, SOLVED_LIPS, SAMPLE_RATE);
        const double second_to_first = response.input.poles[1].imag() / response.input.poles[0].imag();
        const tools::DidgeridooScore score(SOLVED_LIPS.lung_pressure, drone, second_to_first);
        const AudioBuffer performance =
            play(loop, [&](double t) { return score.at(t); }, tools::DidgeridooScore::LENGTH);
        const std::string name = std::string("didgeridoo_") + bore.name;
        write(name + "_performance.wav", together(performance));
        if (dry)
            continue;
        double length = 0.0;
        for (const BoreSegment& segment : bore.profile.segments)
            length += segment.length;
        const double run = std::sqrt(length * length - MOUTH_RISE * MOUTH_RISE);
        InstrumentPlacement points;
        const auto omnidirectional = std::make_shared<const Omnidirectional>();
        points.points.push_back({{}, omnidirectional});
        points.points.push_back({{{-run, 0.0, MOUTH_RISE + NOSE_ABOVE_LIPS}}, omnidirectional});
        write(name + "_studio-8m_kemar.wav", MovingSceneRender::render(
                                                 *designer, points, performance,
                                                 [](double, Pose& from, Pose& to) {
                                                     from = OPEN_END;
                                                     to = LISTENER;
                                                 },
                                                 SceneDesigner::EVERY_IMAGE));
    }
    return 0;
}
