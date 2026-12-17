// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A listening render, not a test: the didgeridoo of the calibration bore played by the calibrated player
// (instruments/didgeridoo/didgeridoo_loop.hpp) through a performance (tools/didgeridoo_score.hpp), and a plain drone.
// What is heard is the pressure a metre from the open end, its volume acceleration radiated as a monopole,
// p = rho / (4 pi r) dU/dt, dry; and the performance again in the 8 m test studio (tests/support/test_rooms.hpp),
// the open end resting on the floor 1.5 m in front of a seated listener, heard through the KEMAR of SADIE II, every
// image kept. Each file is scaled to -1 dBFS at its peak, which is printed.
// Writes renders/didgeridoo_performance.wav, didgeridoo_drone.wav (mono) and didgeridoo_studio-8m_kemar.wav
// (binaural) at the repository root (ignored by git): 32-bit float, 48 kHz. With --dry, the performance alone.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "didgeridoo_score.hpp"
#include "instruments/didgeridoo/didgeridoo_loop.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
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
constexpr double DRONE_LENGTH = 8.0; // s
const Pose OPEN_END{{3.0, 3.0, 0.1}};        // resting on the floor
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

template <class Score>
AudioBuffer play(DidgeridooLoop& loop, const Score& score, double length)
{
    const double radiated = AirDensity::of(AirConditions{}) / (4.0 * std::numbers::pi * DISTANCE);
    const auto frames = static_cast<std::size_t>(length * SAMPLE_RATE);
    std::vector<float> samples(frames);
    for (std::size_t i = 0; i < frames; ++i)
    {
        if (i % CONTROL == 0)
            loop.play(score(static_cast<double>(i) / SAMPLE_RATE));
        samples[i] = static_cast<float>(radiated * loop.step());
    }
    return {{std::move(samples)}, SAMPLE_RATE};
}
} // namespace

int main(int argc, char** argv)
{
    // --dry: the instrument alone, the room left out (a quicker listen)
    const bool dry = argc > 1 && std::string_view(argv[1]) == "--dry";
    const BoreImpedance bore({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS});
    const BoreResponse response = BoreModes::of(bore, BAND_LOW, BAND_HIGH);
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    const double drone = DidgeridooLoop::first_mode(response) * PLAYING_ABOVE_RESONANCE;
    {
        DidgeridooLoop loop(response, tongues, SOLVED_LIPS, SAMPLE_RATE);
        const tools::DidgeridooScore score(SOLVED_LIPS.lung_pressure, drone);
        const AudioBuffer performance =
            play(loop, [&](double t) { return score.at(t); }, tools::DidgeridooScore::LENGTH);
        write("didgeridoo_performance.wav", performance);
        if (dry)
            return 0;
        const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, SAMPLE_RATE));
        const ShoeboxRoom room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
        const SceneDesigner designer(head, room, AirConditions{}, SAMPLE_RATE);
        InstrumentPlacement open_end;
        open_end.points.push_back({{}, std::make_shared<const Omnidirectional>()});
        write("didgeridoo_studio-8m_kemar.wav",
              MovingSceneRender::render(
                  designer, open_end, performance,
                  [](double, Pose& from, Pose& to) {
                      from = OPEN_END;
                      to = LISTENER;
                  },
                  SceneDesigner::EVERY_IMAGE));
    }
    {
        DidgeridooLoop loop(response, tongues, SOLVED_LIPS, SAMPLE_RATE);
        write("didgeridoo_drone.wav", play(
                                          loop,
                                          [](double t) {
                                              Playing p;
                                              p.pressure = t > 0.0 ? SOLVED_LIPS.lung_pressure : 0.0;
                                              p.tongue = 0.5;
                                              return p;
                                          },
                                          DRONE_LENGTH));
    }
    return 0;
}
