// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The ring from one producer to the audio thread (kit/event_queue.hpp): events come out in order, a full ring refuses
// the newest, and a million events between two threads all arrive, in order, none twice.
#include <cstddef>
#include <optional>
#include <thread>

#include "kit/event_queue.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("event_queue");

    EventQueue<int, 4> small;
    report.expect(!small.pop() && small.peek() == nullptr, "empty at first");
    bool pushed = true;
    for (int i = 0; i < 4; ++i)
        pushed = pushed && small.push(i);
    report.expect(pushed && !small.push(4), "four fit, the fifth is refused");
    report.expect(small.peek() != nullptr && *small.peek() == 0, "the oldest seen without taking it");
    bool ordered = true;
    for (int i = 0; i < 4; ++i)
        ordered = ordered && small.pop() == std::optional<int>(i);
    report.expect(ordered && !small.pop(), "out in order, then empty");
    report.expect(small.push(5) && small.pop() == std::optional<int>(5), "the ring goes round");

    constexpr int EVENTS = 1'000'000;
    EventQueue<int, 256> queue;
    std::thread producer([&] {
        for (int i = 0; i < EVENTS;)
            if (queue.push(i))
                ++i;
    });
    int expected = 0;
    bool in_order = true;
    while (expected < EVENTS)
        if (const std::optional<int> event = queue.pop())
        {
            in_order = in_order && *event == expected;
            ++expected;
        }
    producer.join();
    report.expect(in_order && !queue.pop(), "a million events between two threads, in order, each once");
    return report.finish();
}
