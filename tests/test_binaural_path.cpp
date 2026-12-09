// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A source heard through the KU100 of SADIE II, rendered by a path: the ears differ in time exactly as the measured
// response the direction picks, and in level as it does; the sound arrives the extra distance over the speed of sound
// later, and 20 log10(2) dB quieter at twice the distance (plus what the air takes, at that frequency); a listener who
// turns hears the source on the other side; a source facing away sends what its directivity says; a source moving
// around the head glides, without a click.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <string>
#include <vector>

#include "kit/delay_line.hpp"
#include "kit/fft.hpp"
#include "kit/interaural_probe.hpp"
#include "kit/level_meter.hpp"
#include "models/air_conditions.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "modules/propagation/air_absorption.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "scene/geometry/frame.hpp"
#include "scene/geometry/spherical.hpp"
#include "scene/listener/binaural_path.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/path_designer.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double MAX_DELAY = 0.05; // s
constexpr int BLOCK = 256;

struct Ears
{
    std::vector<float> left, right;
};

// a directivity for the test: half the pressure behind the source
class HalfBehind final : public Directivity
{
public:
    double gain(double, const Vector3& direction) const override { return direction.x < 0.0 ? 0.5 : 1.0; }
};

Pose at(double azimuth, double elevation, double distance)
{
    const Vector3 d = spherical::direction_of({azimuth, elevation, 1.0});
    return {{distance * d.x, distance * d.y, distance * d.z}};
}

std::vector<float> impulse(std::size_t count)
{
    std::vector<float> x(count, 0.0f);
    x[0] = 1.0f;
    return x;
}

std::vector<float> sine(double frequency, std::size_t count)
{
    std::vector<float> x(count);
    for (std::size_t n = 0; n < count; ++n)
        x[n] = static_cast<float>(0.5 * std::sin(2.0 * std::numbers::pi * frequency * static_cast<double>(n) / RATE));
    return x;
}

// a path and the source's past it reads
struct Played
{
    BinauralPath path;
    DelayLine source;

    Played()
    {
        path.prepare(RATE);
        source.prepare(BinauralPath::history(RATE, MAX_DELAY, BLOCK));
    }

    // the block of `input` at `from` written into the source's past, heard
    void play(const std::vector<float>& input, std::size_t from, Ears& out)
    {
        const int count = static_cast<int>(std::min<std::size_t>(BLOCK, input.size() - from));
        source.write(input.data() + from, count);
        path.render(source, out.left.data() + from, out.right.data() + from, count);
    }
};

// `input` through one path, in blocks
Ears render(const PathResponse& path, const std::vector<float>& input)
{
    Played played;
    played.path.set(path);
    Ears out{std::vector<float>(input.size(), 0.0f), std::vector<float>(input.size(), 0.0f)};
    for (std::size_t n = 0; n < input.size(); n += BLOCK)
        played.play(input, n, out);
    return out;
}

double rms_db(const std::vector<float>& x, std::size_t from)
{
    return LevelMeter::decibels(LevelMeter::rms(std::span<const float>(x).subspan(from)));
}

// how much louder the left ear is than the right at each of `frequencies`, in dB: what a filter both ears share
// (the air, the interpolation of the delay) leaves alone. Every signal is transformed at the same size, so that the
// same frequencies are compared
constexpr std::size_t RATIO_TRANSFORM = 8192;

std::vector<double> ear_ratios(std::span<const float> left, std::span<const float> right,
                               const std::vector<double>& frequencies)
{
    constexpr std::size_t size = RATIO_TRANSFORM;
    const auto spectrum = [](std::span<const float> x) {
        std::vector<std::complex<double>> s(size);
        for (std::size_t n = 0; n < x.size(); ++n)
            s[n] = x[n];
        Fft::transform(s, false);
        return s;
    };
    const auto l = spectrum(left), r = spectrum(right);
    std::vector<double> ratios;
    for (const double f : frequencies)
    {
        const auto k = static_cast<std::size_t>(std::lround(f / RATE * static_cast<double>(size)));
        ratios.push_back(20.0 * std::log10(std::abs(l[k]) / std::abs(r[k])));
    }
    return ratios;
}

// the largest second difference: a click is a sudden step, a sine's curvature is small and smooth
double sharpest(const std::vector<float>& x, std::size_t from)
{
    double worst = 0.0;
    for (std::size_t n = from + 1; n + 1 < x.size(); ++n)
        worst = std::max(worst, std::fabs(static_cast<double>(x[n + 1]) - 2.0 * x[n] + x[n - 1]));
    return worst;
}
} // namespace

int main()
{
    test::TestReport report("binaural_path");
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::ku100, RATE));
    const PathDesigner designer(head);
    const Omnidirectional omni;
    const AirConditions air;
    const Pose listener{};
    const std::size_t lag_range = head.length - 1;

    // each ear differs from the other as the measured response the direction picks
    const std::vector<double> bands{250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 12000.0};
    bool same_time = true, same_level = true;
    double worst_level = 0.0;
    for (const auto& [azimuth, elevation] :
         std::vector<std::pair<double, double>>{{30, 0}, {90, 0}, {135, 10}, {200, -20}, {270, 0}, {320, 45}})
    {
        const Pose source = at(azimuth, elevation, 2.0);
        const Ears out = render(designer.design(source, omni, listener, air), impulse(4096));
        const std::size_t measured = designer.grid().nearest(SphericalPosition{azimuth, elevation, 1.0});
        same_time = same_time && InterauralProbe::lag(out.left, out.right, lag_range) ==
                                     InterauralProbe::lag(head.left_of(measured), head.right_of(measured), lag_range);
        const std::vector<double> heard = ear_ratios(out.left, out.right, bands);
        const std::vector<double> measured_ratios = ear_ratios(head.left_of(measured), head.right_of(measured), bands);
        for (std::size_t b = 0; b < bands.size(); ++b)
        {
            const double level = std::fabs(heard[b] - measured_ratios[b]);
            worst_level = std::max(worst_level, level);
            same_level = same_level && level < 0.01;
        }
    }
    report.expect(same_time, "the time between the ears is the measured response's, in every direction");
    report.expect(same_level, "the level between the ears, from 250 Hz to 12 kHz, is the measured response's within "
                              "0.01 dB (worst " + std::to_string(worst_level) + " dB)");

    // two metres further: later by 2 / c
    const Ears near = render(designer.design(at(0, 0, 1.0), omni, listener, air), impulse(4096));
    const Ears far = render(designer.design(at(0, 0, 3.0), omni, listener, air), impulse(4096));
    const double expected_lag = 2.0 / SoundSpeed::of(air) * RATE;
    const long lag = InterauralProbe::lag(near.left, far.left, 1024);
    report.expect(std::fabs(static_cast<double>(lag) - expected_lag) <= 1.0,
                  "two metres further, the sound arrives 2 / c later (" + std::to_string(lag) + " samples, expected " +
                      std::to_string(expected_lag) + ")");

    // twice as far: 20 log10(2) dB quieter, and what the air takes over the extra two metres
    constexpr double TONE = 500.0;
    const std::vector<float> tone = sine(TONE, 96000);
    const Ears two = render(designer.design(at(0, 0, 2.0), omni, listener, air), tone);
    const Ears four = render(designer.design(at(0, 0, 4.0), omni, listener, air), tone);
    const double expected_drop = 20.0 * std::log10(2.0) - 20.0 * std::log10(AirAbsorption::amplitude_after(2.0, TONE, air));
    const double drop = rms_db(two.left, 4800) - rms_db(four.left, 4800);
    report.expect(std::fabs(drop - expected_drop) < 0.01, "twice as far, " + std::to_string(drop) +
                                                              " dB quieter (expected " + std::to_string(expected_drop) +
                                                              ": the spreading and the air)");

    // the listener turns to the left: a source ahead of the room is now on the right
    const Pose turned{{}, 90.0, 0.0, 0.0};
    const Ears heard = render(designer.design({{2.0, 0.0, 0.0}}, omni, turned, air), impulse(4096));
    const std::size_t right_side = designer.grid().nearest(SphericalPosition{270.0, 0.0, 1.0});
    report.expect(InterauralProbe::lag(heard.left, heard.right, lag_range) ==
                          InterauralProbe::lag(head.left_of(right_side), head.right_of(right_side), lag_range) &&
                      InterauralProbe::level_difference(heard.left, heard.right) < 0.0,
                  "a listener turned to the left hears a source of the room's front on the right");

    // a source facing away sends what its directivity sends behind it
    const HalfBehind half;
    const Ears toward = render(designer.design({{2.0, 0.0, 0.0}, 180.0, 0.0, 0.0}, half, listener, air), impulse(4096));
    const Ears away = render(designer.design({{2.0, 0.0, 0.0}, 0.0, 0.0, 0.0}, half, listener, air), impulse(4096));
    bool halved = true;
    for (std::size_t n = 0; n < toward.left.size(); ++n)
        halved = halved && std::fabs(away.left[n] - 0.5f * toward.left[n]) <= 1e-6f * (1.0f + std::fabs(toward.left[n]));
    report.expect(halved, "a source facing away sends what its directivity sends behind it");

    // a source going around the head, its path designed again every block, glides without a click
    const std::vector<float> hum = sine(200.0, 48000);
    Played moving;
    Ears glided{std::vector<float>(hum.size(), 0.0f), std::vector<float>(hum.size(), 0.0f)};
    for (std::size_t n = 0; n < hum.size(); n += BLOCK)
    {
        const double azimuth = 20.0 + 60.0 * static_cast<double>(n) / static_cast<double>(hum.size());
        moving.path.set(designer.design(at(azimuth, 0.0, 2.0), omni, listener, air));
        moving.play(hum, n, glided);
    }
    const double still = std::max(sharpest(render(designer.design(at(20.0, 0.0, 2.0), omni, listener, air), hum).left, 2400),
                                  sharpest(render(designer.design(at(80.0, 0.0, 2.0), omni, listener, air), hum).left, 2400));
    const double motion = sharpest(glided.left, 2400);
    report.expect(motion <= 1.25 * still, "a source moving around the head glides without a click (sharpest step " +
                                              std::to_string(motion) + ", still " + std::to_string(still) + ")");
    return report.finish();
}
