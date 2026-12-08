// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A sound path rendered without a host: events in time handed to an engine, which renders in blocks as a host would
// call it. Each event lands on its exact sample: a block is cut where the next event falls.
#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "constants/audio.hpp"
#include "models/audio_buffer.hpp"

namespace grms
{
// something that happens at a time, in seconds
template <class Event>
concept TimedEvent = requires(const Event& event) {
    { event.time } -> std::convertible_to<double>;
};

// an engine that takes events and writes (or adds) blocks of sound into zeroed channels
template <class Engine, class Event>
concept OfflineEngine = TimedEvent<Event> && requires(Engine& engine, const Event& event, float* const* channels,
                                                      int frames) {
    engine.handle(event);
    engine.render(channels, frames);
};

class OfflineRenderer
{
public:
    // `seconds` of `channel_count` channels; the events may come in any order, those at one sample keep theirs
    template <class Event, OfflineEngine<Event> Engine>
    static AudioBuffer render(Engine& engine, std::vector<Event> events, int channel_count, double sample_rate,
                              double seconds, int block_frames = audio::OFFLINE_BLOCK_FRAMES)
    {
        if (channel_count < 1 || !(sample_rate > 0.0) || !(seconds >= 0.0) || block_frames < 1)
            throw std::invalid_argument("an offline rendering needs channels, a sample rate, a length and blocks");
        std::stable_sort(events.begin(), events.end(),
                         [](const Event& a, const Event& b) { return a.time < b.time; });

        AudioBuffer out;
        out.sample_rate = sample_rate;
        out.channels.assign(static_cast<std::size_t>(channel_count),
                            std::vector<float>(static_cast<std::size_t>(std::ceil(seconds * sample_rate)), 0.0f));
        const std::size_t total = out.frames();
        std::vector<float*> pointers(out.channels.size());

        std::size_t next = 0, position = 0;
        while (position < total)
        {
            while (next < events.size() && sample_of(events[next].time, sample_rate) <= position)
                engine.handle(events[next++]);
            std::size_t end = std::min(total, position + static_cast<std::size_t>(block_frames));
            if (next < events.size())
                end = std::min(end, sample_of(events[next].time, sample_rate));
            for (std::size_t c = 0; c < pointers.size(); ++c)
                pointers[c] = out.channels[c].data() + position;
            engine.render(pointers.data(), static_cast<int>(end - position));
            position = end;
        }
        return out;
    }

private:
    static std::size_t sample_of(double time, double sample_rate)
    {
        return static_cast<std::size_t>(std::max(0.0, std::round(time * sample_rate)));
    }
};
} // namespace grms
