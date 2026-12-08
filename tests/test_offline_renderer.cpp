// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The offline renderer hands each event to the engine on its exact sample, whatever their order, renders blocks no
// longer than a host's, and gives every channel the asked length.
#include <cmath>
#include <vector>

#include "kit/offline_renderer.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
struct Click
{
    double time;      // s
    float amplitude;
};

// writes each click it is handed as one sample at the start of the next block, on every channel
class ClickEngine
{
public:
    void handle(const Click& click) { pending_ += click.amplitude; }

    void render(float* const* channels, int frames)
    {
        longest_block = std::max(longest_block, frames);
        shortest_block = std::min(shortest_block, frames);
        if (pending_ != 0.0f && frames > 0)
            for (int c = 0; c < channel_count; ++c)
                channels[c][0] += pending_;
        pending_ = 0.0f;
    }

    int channel_count = 2;
    int longest_block = 0;
    int shortest_block = 1 << 30;

private:
    float pending_ = 0.0f;
};

void check_placement(test::TestReport& report)
{
    constexpr double RATE = 44100.0;
    ClickEngine engine;
    // out of order, two at one sample, one on a block boundary, one at zero, one after the end
    const std::vector<Click> clicks{{0.5, 1.0f}, {0.0, 0.25f}, {256.0 / RATE, 0.5f}, {0.01, 0.125f},
                                    {0.01, 0.0625f}, {2.0, 8.0f}};
    const AudioBuffer out = OfflineRenderer::render(engine, clicks, 2, RATE, 1.0);

    report.expect(out.channels.size() == 2 && out.frames() == 44100, "every channel has the asked length");
    report.expect(out.sample_rate == RATE, "the buffer keeps its sample rate");
    const auto& left = out.channels[0];
    report.expect(left[0] == 0.25f, "an event at zero lands on the first sample");
    report.expect(left[256] == 0.5f, "an event on a block boundary lands on its sample");
    report.expect(left[441] == 0.1875f, "two events on one sample both land on it");
    report.expect(left[22050] == 1.0f, "an event given first in the list but later in time lands on its sample");
    double total = 0.0;
    for (const float s : left)
        total += s;
    report.expect(total == 0.25 + 0.5 + 0.1875 + 1.0, "nothing else is written, an event after the end is not heard");
    report.expect(out.channels[1] == left, "every channel is rendered");
    report.expect(engine.longest_block <= audio::OFFLINE_BLOCK_FRAMES && engine.shortest_block >= 1,
                  "no block is longer than a host's, none is empty");
}

void check_length(test::TestReport& report)
{
    ClickEngine engine;
    engine.channel_count = 1;
    const AudioBuffer out = OfflineRenderer::render(engine, std::vector<Click>{}, 1, 48000.0, 0.0105, 64);
    report.expect(out.frames() == static_cast<std::size_t>(std::ceil(0.0105 * 48000.0)),
                  "the length is rounded up to a whole sample");
    report.expect(engine.longest_block == 64, "the block size can be chosen");
}
} // namespace

int main()
{
    test::TestReport report("offline_renderer");
    check_placement(report);
    check_length(report);
    return report.finish();
}
