// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The convolver plays its response without latency, and a new response crossfades in: linearly by steps of GAIN_STEP
// samples (each at the mean of its samples' gains), over the samples asked, after which only the new one is heard.
// Faded in from silence or out to it, the response rises or falls linearly at every sample. Long responses, summed
// sixteen products at a time, give the convolution's definition, each output its own.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "kit/fir_convolver.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
using Mono = FirConvolver<16, 1>;

// the old response's share at sample `n` of a fade over `fade` samples: its step's mean linear gain
float stepped_gain(int n, int fade)
{
    const int start = n - n % Mono::GAIN_STEP;
    const int length = std::min(Mono::GAIN_STEP, fade - start);
    return (static_cast<float>(fade - start) - 0.5f * static_cast<float>(length - 1)) / static_cast<float>(fade);
}

std::vector<float> float_noise(std::size_t count, unsigned seed)
{
    const std::vector<double> samples = test::noise(count, seed);
    std::vector<float> narrowed(samples.size());
    std::transform(samples.begin(), samples.end(), narrowed.begin(), [](double x) { return static_cast<float>(x); });
    return narrowed;
}
}

int main()
{
    test::TestReport report("fir_convolver");
    const std::vector<float> a{0.5f, -0.25f, 0.125f, 0.0625f}, b{-1.0f, 0.75f, 0.0f, 0.25f};

    Mono convolver;
    convolver.set({a}, 10);
    std::vector<float> impulse_response;
    for (int n = 0; n < 6; ++n)
        impulse_response.push_back(convolver.process(n == 0 ? 1.0f : 0.0f)[0]);
    report.expect(impulse_response == std::vector<float>{0.5f, -0.25f, 0.125f, 0.0625f, 0.0f, 0.0f},
                  "an impulse gives the response back, from its first sample");

    // a constant input: the output is the sum of the taps of the response playing
    constexpr int FADE = 4 * Mono::GAIN_STEP + Mono::GAIN_STEP / 2; // the last step shorter
    const float sum_a = 0.4375f, sum_b = 0.0f;
    for (int n = 0; n < 4; ++n)
        convolver.process(1.0f);
    convolver.set({b}, FADE);
    bool linear = true;
    for (int n = 0; n < FADE; ++n)
    {
        const float g = stepped_gain(n, FADE);
        const float expected = g * sum_a + (1.0f - g) * sum_b;
        linear = linear && std::fabs(convolver.process(1.0f)[0] - expected) < 1e-6f;
    }
    report.expect(linear, "the new response crossfades in linearly, by steps");
    report.expect(std::fabs(convolver.process(1.0f)[0] - sum_b) < 1e-6f, "after the fade, only the new response");

    // responses coming faster than the fades: none interrupts the one fading, the newest waits, nothing jumps
    Mono busy;
    const std::vector<float> c{0.2f, 0.2f, 0.2f, 0.2f}; // sum 0.8
    busy.set({a}, FADE);
    float previous = 0.0f;
    for (int n = 0; n < 4; ++n)
        previous = busy.process(1.0f)[0];
    bool smooth = true;
    const float largest_step = (sum_a - sum_b + 0.8f) * Mono::GAIN_STEP / FADE + 1e-6f;
    for (int n = 0; n < 6 * FADE; ++n)
    {
        if (n % 3 == 0)
            busy.set({n % 2 == 0 ? b : c}, FADE);
        const float y = busy.process(1.0f)[0];
        smooth = smooth && std::fabs(y - previous) <= largest_step;
        previous = y;
    }
    report.expect(smooth, "a response set during a fade waits for it: the output never jumps");
    for (int n = 0; n < 3 * FADE; ++n)
        previous = busy.process(1.0f)[0];
    report.expect(std::fabs(previous - 0.8f) < 1e-6f, "the newest response is the one heard in the end");

    // faded out: linearly down to silence, then nothing
    Mono fading;
    fading.set({a}, FADE);
    for (int n = 0; n < 4; ++n)
        fading.process(1.0f);
    fading.fade_out(FADE);
    bool down = true;
    for (int n = 0; n < FADE; ++n)
        down = down && std::fabs(fading.process(1.0f)[0] - static_cast<float>(FADE - n) / FADE * sum_a) < 1e-6f;
    report.expect(down, "faded out, the response falls linearly, at every sample");
    report.expect(fading.process(1.0f)[0] == 0.0f, "after the fade out, silence");

    // faded in from silence, its past primed: linearly up from nothing, at every sample
    Mono rising;
    rising.fade_in({a}, FADE);
    rising.prime([](std::size_t) { return 1.0f; });
    bool up = true;
    for (int n = 0; n < FADE; ++n)
        up = up && std::fabs(rising.process(1.0f)[0] - static_cast<float>(n) / FADE * sum_a) < 1e-6f;
    report.expect(up, "faded in from silence, the response rises linearly, at every sample");
    report.expect(std::fabs(rising.process(1.0f)[0] - sum_a) < 1e-6f, "after the fade in, the response whole");

    Mono empty;
    report.expect(empty.process(1.0f)[0] == 0.0f, "with no response, silence");
    // two long responses of a length that is no whole step (250 taps), on noise: the definition, in double, per output
    constexpr std::size_t TAPS = 250, SAMPLES = 2000;
    const std::vector<float> noise = float_noise(SAMPLES, 1);
    const std::vector<float> left = float_noise(TAPS, 2), right = float_noise(TAPS, 3);
    FirConvolver<256, 2> ears;
    ears.set({left, right}, 1);
    double worst = 0.0, scale = 0.0;
    for (std::size_t n = 0; n < SAMPLES; ++n)
    {
        const auto y = ears.process(noise[n]);
        for (std::size_t o = 0; o < 2; ++o)
        {
            const std::vector<float>& h = o == 0 ? left : right;
            double expected = 0.0;
            for (std::size_t k = 0; k < TAPS && k <= n; ++k)
                expected += static_cast<double>(h[k]) * noise[n - k];
            worst = std::max(worst, std::fabs(y[o] - expected));
            scale = std::max(scale, std::fabs(expected));
        }
    }
    report.expect(worst < 1e-5 * scale, "long responses give the convolution's definition, each output its own");
    return report.finish();
}
