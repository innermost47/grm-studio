// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The song's clock (GRM Hand Pan's Transport, its own clock): played, paused, stopped (back to the start), at a tempo.
// Any thread asks; the audio thread advances it, block after block, and leaves where it is for the interface to show.
#pragma once

#include <algorithm>
#include <atomic>

#include "constants/transport.hpp"
#include "models/clock_block.hpp"

namespace grms
{
class Transport
{
public:
    // any thread
    void play() { requested_.store(Request::play); }
    void pause() { requested_.store(Request::pause); }
    void stop() { requested_.store(Request::stop); }
    void set_tempo(double bpm) { tempo_.store(std::clamp(bpm, transport::TEMPO_MIN, transport::TEMPO_MAX)); }
    double tempo() const { return tempo_.load(); }

    // any thread: what the interface shows (the beat at the last block's start, and whether it plays)
    double shown_beat() const { return shown_beat_.load(); }
    bool shown_playing() const { return shown_playing_.load(); }

    // audio thread: the block of `samples` that starts now, at `sample_rate`
    ClockBlock advance(double sample_rate, int samples)
    {
        apply_request();
        ClockBlock block;
        block.tempo = tempo_.load();
        block.playing = playing_;
        block.start_beat = beat_;
        block.beats_per_sample = sample_rate > 0.0 ? block.tempo / transport::SECONDS_PER_MINUTE / sample_rate : 0.0;
        if (playing_)
            beat_ += block.beats_per_sample * samples;
        shown_beat_.store(block.start_beat);
        shown_playing_.store(block.playing);
        return block;
    }

private:
    enum class Request
    {
        none,
        play,
        pause,
        stop
    };

    void apply_request()
    {
        switch (requested_.exchange(Request::none))
        {
        case Request::play:
            playing_ = true;
            break;
        case Request::pause:
            playing_ = false;
            break;
        case Request::stop:
            playing_ = false;
            beat_ = 0.0;
            break;
        case Request::none:
            break;
        }
    }

    std::atomic<Request> requested_{Request::none};
    std::atomic<double> tempo_{transport::TEMPO_DEFAULT};
    std::atomic<double> shown_beat_{0.0};
    std::atomic<bool> shown_playing_{false};
    bool playing_ = false; // audio thread
    double beat_ = 0.0;    // audio thread
};
} // namespace grms
