// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A scene redesigned while it plays, in the 8 m test studio through the KEMAR of SADIE II: a 500 Hz tone from a source
// walking at 1 m/s, then heard by a listener turning their head 90 degrees in a second, then from a point 30 cm off the
// centre of an instrument turning 90 degrees in a second (scene/instrument_points.hpp), each redesigned every 10 ms
// (scene/moving_scene_render.hpp, scene/scene_source.hpp, scene/path_slots.hpp). Each reflection follows its image: its
// delay glides, the images that come and go fade. No click: in every 5 ms of each ear, the largest second difference is
// within a quarter of a pure tone's as loud as the window's peak, 2 (1 - cos w) A, as it is when the scene stands
// still. The motion changes each ear's level and the tone's frequency (the Doppler shift, 0.3 % at 1 m/s), neither of
// which this ratio sees.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/audio_buffer.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/moving_scene_render.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double TONE = 500.0;            // Hz
constexpr double SECONDS = 1.2;           // the first 0.2 s still: the paths and the tail fill
constexpr double STILL_SECONDS = 0.2;
constexpr std::size_t WINDOW = 240;     // 5 ms
constexpr double SMOOTHNESS = 1.25;

const Pose SOURCE{{3.0, 3.0, 0.8}};
const Pose LISTENER{{4.5, 3.0, 1.2}, 180.0};

using Motion = MovingSceneRender::Motion;

// the largest, over windows, of the window's largest second difference over a pure tone's as loud as its peak
double roughness(const std::vector<float>& x, std::size_t from)
{
    const double tone = 2.0 * (1.0 - std::cos(2.0 * std::numbers::pi * TONE / RATE));
    double roughest = 0.0;
    for (std::size_t start = std::max<std::size_t>(from, 2); start + WINDOW <= x.size(); start += WINDOW)
    {
        double peak = 0.0, second = 0.0;
        for (std::size_t n = start; n < start + WINDOW; ++n)
        {
            peak = std::max(peak, std::fabs(static_cast<double>(x[n])));
            second = std::max(second, std::fabs(static_cast<double>(x[n]) - 2.0 * x[n - 1] + x[n - 2]));
        }
        roughest = std::max(roughest, second / (tone * peak));
    }
    return roughest;
}

// `motion` from STILL_SECONDS on, the instrument and the listener where they start before; the tone played from one
// point of the instrument, `point` in its axes
AudioBuffer render(const SceneDesigner& designer, const Motion& motion, const Vector3& point = {})
{
    const auto length = static_cast<std::size_t>(SECONDS * RATE);
    AudioBuffer tone;
    tone.sample_rate = RATE;
    tone.channels.assign(1, std::vector<float>(length));
    for (std::size_t n = 0; n < length; ++n)
        tone.channels[0][n] =
            static_cast<float>(std::sin(2.0 * std::numbers::pi * TONE * static_cast<double>(n) / RATE));
    const InstrumentPlacement instrument{{}, {{{point}, std::make_shared<const Omnidirectional>()}}};
    return MovingSceneRender::render(
        designer, instrument, tone,
        [&](double t, Pose& source, Pose& listener) {
            source = SOURCE;
            listener = LISTENER;
            if (t >= STILL_SECONDS)
                motion(t - STILL_SECONDS, source, listener);
        },
        SceneDesigner::EVERY_IMAGE);
}

void check(test::TestReport& report, const std::string& what, const AudioBuffer& heard)
{
    const auto from = static_cast<std::size_t>(STILL_SECONDS * RATE);
    const double left = roughness(heard.channels[0], from), right = roughness(heard.channels[1], from);
    report.expect(left <= SMOOTHNESS && right <= SMOOTHNESS,
                  what + ": no click, every 5 ms within a quarter of a pure tone's second difference (left " +
                      std::to_string(left) + ", right " + std::to_string(right) + ")");
}
} // namespace

int main()
{
    test::TestReport report("moving_scene");
    const AirConditions air;
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
    const SceneDesigner designer(head, RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio), air, RATE);

    check(report, "the still scene", render(designer, [](double, Pose&, Pose&) {}));
    const AudioBuffer walking = render(designer, [](double t, Pose& source, Pose&) {
        source.position.y = SOURCE.position.y - t; // 1 m/s across the listener's view
    });
    check(report, "a source walking", walking);
    const AudioBuffer turning = render(designer, [](double t, Pose&, Pose& listener) {
        listener.yaw = LISTENER.yaw + 90.0 * t;
    });
    check(report, "a listener turning their head", turning);
    const AudioBuffer turned = render(
        designer, [](double t, Pose& instrument, Pose&) { instrument.yaw = SOURCE.yaw + 90.0 * t; }, {0.3, 0.0, 0.0});
    check(report, "an instrument turning", turned);
    return report.finish();
}
