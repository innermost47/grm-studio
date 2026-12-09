// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The convolver plays its response without latency, and a new response crossfades in: linearly, over the samples
// asked, after which only the new one is heard. Faded out, it falls to silence the same way.
#include <cmath>
#include <cstddef>
#include <vector>

#include "kit/fir_convolver.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("fir_convolver");
    const std::vector<float> a{0.5f, -0.25f, 0.125f, 0.0625f}, b{-1.0f, 0.75f, 0.0f, 0.25f};

    FirConvolver<8> convolver;
    convolver.set(a, 10);
    std::vector<float> impulse_response;
    for (int n = 0; n < 6; ++n)
        impulse_response.push_back(convolver.process(n == 0 ? 1.0f : 0.0f));
    report.expect(impulse_response == std::vector<float>{0.5f, -0.25f, 0.125f, 0.0625f, 0.0f, 0.0f},
                  "an impulse gives the response back, from its first sample");

    // a constant input: the output is the sum of the taps of the response playing
    constexpr int FADE = 8;
    const float sum_a = 0.4375f, sum_b = 0.0f;
    for (int n = 0; n < 4; ++n)
        convolver.process(1.0f);
    convolver.set(b, FADE);
    bool linear = true;
    for (int n = 0; n < FADE; ++n)
    {
        const float g = static_cast<float>(FADE - n) / FADE; // the old response's share
        const float expected = g * sum_a + (1.0f - g) * sum_b;
        linear = linear && std::fabs(convolver.process(1.0f) - expected) < 1e-6f;
    }
    report.expect(linear, "the new response crossfades in linearly");
    report.expect(std::fabs(convolver.process(1.0f) - sum_b) < 1e-6f, "after the fade, only the new response");

    // responses coming faster than the fades: none interrupts the one fading, the newest waits, nothing jumps
    FirConvolver<8> busy;
    const std::vector<float> c{0.2f, 0.2f, 0.2f, 0.2f}; // sum 0.8
    busy.set(a, FADE);
    float previous = 0.0f;
    for (int n = 0; n < 4; ++n)
        previous = busy.process(1.0f);
    bool smooth = true;
    const float largest_step = (sum_a - sum_b + 0.8f) / FADE + 1e-6f;
    for (int n = 0; n < 6 * FADE; ++n)
    {
        if (n % 3 == 0)
            busy.set(n % 2 == 0 ? b : c, FADE);
        const float y = busy.process(1.0f);
        smooth = smooth && std::fabs(y - previous) <= largest_step;
        previous = y;
    }
    report.expect(smooth, "a response set during a fade waits for it: the output never jumps");
    for (int n = 0; n < 3 * FADE; ++n)
        previous = busy.process(1.0f);
    report.expect(std::fabs(previous - 0.8f) < 1e-6f, "the newest response is the one heard in the end");

    // faded out: linearly down to silence, then nothing
    FirConvolver<8> fading;
    fading.set(a, FADE);
    for (int n = 0; n < 4; ++n)
        fading.process(1.0f);
    fading.fade_out(FADE);
    bool down = true;
    for (int n = 0; n < FADE; ++n)
        down = down && std::fabs(fading.process(1.0f) - static_cast<float>(FADE - n) / FADE * sum_a) < 1e-6f;
    report.expect(down, "faded out, the response falls linearly");
    report.expect(fading.process(1.0f) == 0.0f, "after the fade out, silence");

    FirConvolver<8> empty;
    report.expect(empty.process(1.0f) == 0.0f, "with no response, silence");
    return report.finish();
}
