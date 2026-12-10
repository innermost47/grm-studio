// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan from where it radiates (instruments/handpan/handpan_engine.hpp, instruments/handpan/shell_layout.hpp):
// D Kurd at 48 kHz. Its points add up to what one hears from it as one; a finger's click is heard from the field it
// struck, the other fields 30 dB below it; each point sits where the shell is, facing out of it, the ring laid as the
// two channels lay it, the Gu below. The mono and stereo renders stay v0.2.3's bit for bit (test_reference_handpan).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

#include "constants/handpan/body.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "kit/offline_renderer.hpp"
#include "models/audio_buffer.hpp"
#include "models/pose.hpp"
#include "scene/geometry/frame.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr double RATE = 48000.0;
constexpr double SECONDS = 1.5;
constexpr double ROUNDING = 1e-6;     // of the peak: the points summed in another order, each a float
constexpr double CLICK_SECONDS = 0.002; // the click and the first of the modes, before the fields exchange much
constexpr double CLICK_DOMINANCE = 1e3; // 30 dB: the sympathy brings the others to 31.5 dB below in 2 ms

AudioBuffer render(const SoundModel& sound, EngineOutput output, int channels, const std::vector<TimedTouch>& touches)
{
    HandpanEngine engine(output);
    engine.set_model(&sound);
    return OfflineRenderer::render(engine, touches, channels, RATE, SECONDS);
}

double energy(const std::vector<float>& x, std::size_t count)
{
    double sum = 0.0;
    for (std::size_t n = 0; n < count; ++n)
        sum += static_cast<double>(x[n]) * x[n];
    return sum;
}

double dot(const Vector3& a, const Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
} // namespace

int main()
{
    test::TestReport report("handpan_points");
    Settings settings;
    settings.notes.assign(D_KURD.begin(), D_KURD.end());
    const HandpanModel model = HandpanInstrument::solve(settings, RATE);
    const SoundModel& sound = model.sound();
    const int points = sound.field_count + 1;

    HandpanEngine probe(EngineOutput::points);
    report.expect(probe.channel_count() == 0, "no points before a model");
    probe.set_model(&sound);
    report.expect(probe.channel_count() == points, "one point per field and the Gu");

    // a phrase over the whole instrument, a few strikes at once
    std::vector<TimedTouch> phrase;
    for (std::size_t i = 0; i < settings.notes.size(); ++i)
        phrase.push_back({0.1 * static_cast<double>(i), settings.notes[i], 40 + 9 * static_cast<int>(i)});
    phrase.push_back({0.35, settings.notes[0], 110});
    const AudioBuffer mono = render(sound, EngineOutput::mono, 1, phrase);
    const AudioBuffer spread = render(sound, EngineOutput::points, points, phrase);
    double peak = 0.0, worst = 0.0;
    for (std::size_t n = 0; n < mono.channels[0].size(); ++n)
    {
        double sum = 0.0;
        for (const std::vector<float>& point : spread.channels)
            sum += point[n];
        peak = std::max(peak, std::fabs(static_cast<double>(mono.channels[0][n])));
        worst = std::max(worst, std::fabs(sum - mono.channels[0][n]));
    }
    report.expect(peak > 0.0 && worst <= ROUNDING * peak,
                  "the points add up to the pressure heard as one (" + std::to_string(worst / peak * 1e9) +
                      " ppb of the peak)");

    // one strike on each field in turn: the start is heard from that field (the other fields only through the
    // sympathy; the Gu answers the struck field's breathing, 17 to 28 dB below it here)
    const auto start = static_cast<std::size_t>(CLICK_SECONDS * RATE);
    double weakest = 1e300; // the struck field's energy over the other fields', the lowest of the strikes
    for (int f = 0; f < sound.field_count; ++f)
    {
        const AudioBuffer one = render(sound, EngineOutput::points, points,
                                       {{0.0, settings.notes[static_cast<std::size_t>(f)], 100}});
        double others = 0.0;
        for (int p = 0; p < sound.field_count; ++p)
            if (p != f)
                others += energy(one.channels[static_cast<std::size_t>(p)], start);
        const double struck = energy(one.channels[static_cast<std::size_t>(f)], start);
        weakest = std::min(weakest, struck / others);
    }
    report.expect(weakest > CLICK_DOMINANCE,
                  "a strike starts from the field it struck, 30 dB above the other fields (" +
                      std::to_string(10.0 * std::log10(weakest)) + " dB)");

    // where they sit
    const std::vector<Pose> poses = ShellLayout::points(sound, settings.notes);
    const double top = HANG_HEIGHT / 2.0, rim = DING_SHELL_DIAMETER / 2.0;
    report.expect(poses.size() == static_cast<std::size_t>(points), "a pose per point");
    const Pose& ding = poses.front();
    report.expect(std::fabs(ding.position.z - top) < 1e-12 && std::hypot(ding.position.x, ding.position.y) < 1e-12 &&
                      std::fabs(ding.pitch - 90.0) < 1e-9,
                  "the ding at the top of the shell, facing up");
    const Pose& gu = poses.back();
    report.expect(std::fabs(gu.position.z + top) < 1e-12 && std::fabs(gu.pitch + 90.0) < 1e-9,
                  "the Gu under the instrument, facing down");
    const double ring = std::hypot(poses[1].position.x, poses[1].position.y);
    bool on_shell = ring > std::sqrt(sound.fields[0].area / std::numbers::pi) && ring < rim;
    for (std::size_t f = 1; f < static_cast<std::size_t>(sound.field_count); ++f)
    {
        const Vector3& at = poses[f].position;
        const Vector3 facing = Frame(poses[f]).to_room(Vector3{1.0, 0.0, 0.0});
        const Vector3 out{facing.x - at.x, facing.y - at.y, facing.z - at.z};
        on_shell = on_shell && std::fabs(std::hypot(at.x, at.y) - ring) < 1e-12 &&
                   std::fabs((at.x * at.x + at.y * at.y) / (rim * rim) + at.z * at.z / (top * top) - 1.0) < 1e-12 &&
                   dot(out, at) > 0.0 && out.z > 0.0;
    }
    report.expect(on_shell, "the ring's fields between the ding and the rim, on the shell, facing out of it");
    // D Kurd: the lowest of the ring is its second note, the next its third
    report.expect(poses[1].position.x < 0.0 && std::fabs(poses[1].position.y) < 1e-12 && poses[2].position.y > 0.0,
                  "the lowest field toward the player, the next on their left");
    return report.finish();
}
