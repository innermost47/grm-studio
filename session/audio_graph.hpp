// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What plays the room on the audio thread: each instrument renders one output per point it radiates from
// (session/instrument_voice.hpp), and the room hears every point (scene/room_scene.hpp) on the threads given
// (kit/realtime_workers.hpp). At the start of each block the newest scene designed and each instrument's newest model
// are taken from their solvers; the notes sent since (kit/event_queue.hpp) are played at their sample of the block.
// Nothing is allocated, locked or solved while it plays: prepare() sizes everything, off the audio thread.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include "constants/session.hpp"
#include "kit/event_queue.hpp"
#include "kit/realtime_workers.hpp"
#include "kit/solver_worker.hpp"
#include "models/note_event.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "session/instrument_voice.hpp"

namespace grms
{
class AudioGraph
{
public:
    using SceneWorker = SolverWorker<SceneRequest, SceneDesign>;

    // off the audio thread: `voices` played in this order, their points the scene's sources in the same order (as
    // scene/instrument_points.hpp lays them), heard in `designer`'s room as `scene` designs it, along `paths` paths
    // per point at most, `max_block` samples at a time at most; `workers` (none: the audio thread alone) hear the
    // points with the audio thread. The voices, the worker and the threads outlive the graph's use
    void prepare(const SceneDesigner& designer, std::vector<InstrumentVoice*> voices, SceneWorker& scene,
                 std::size_t paths, int max_block, RealtimeWorkers* workers = nullptr)
    {
        voices_ = std::move(voices);
        scene_worker_ = &scene;
        block_ = std::max(1, max_block);
        std::size_t points = 0;
        for (const InstrumentVoice* voice : voices_)
        {
            if (voice->max_points() < 0 || voice->max_points() > static_cast<int>(session::MAX_INSTRUMENT_POINTS))
                throw std::invalid_argument("an instrument radiates from too many points for the audio graph");
            points += static_cast<std::size_t>(voice->max_points());
        }
        scene_.prepare(designer.sample_rate(), designer.air(), points, std::min(paths, designer.max_paths()),
                       designer.max_delay(), block_);
        scene_.use(workers);
        outputs_.assign(points * static_cast<std::size_t>(block_), 0.0f);
        heard_.assign(points, nullptr);
        playing_.assign(voices_.size(), 0);
        design_ = nullptr;
    }

    // any one thread but the audio one (the message thread, a MIDI input): a note for the next block; false when too
    // many wait (it is dropped)
    bool play(const NoteEvent& event) { return events_.push(event); }

    // audio thread: `count` samples of the room as the listener hears it, written into each ear
    void process(float* left, float* right, int count)
    {
        std::fill_n(left, count, 0.0f);
        std::fill_n(right, count, 0.0f);
        for (int done = 0; done < count; done += block_)
        {
            const int n = std::min(block_, count - done);
            process_block(left + done, right + done, n);
        }
    }

    // audio thread: every sound stopped (the instruments, the paths, the tail)
    void silence()
    {
        for (InstrumentVoice* voice : voices_)
            voice->silence();
        scene_.silence();
    }

private:
    // a block of up to block_ samples, added into each ear
    void process_block(float* left, float* right, int count)
    {
        take_scene();
        std::size_t heard = 0, first = 0;
        for (std::size_t v = 0; v < voices_.size(); ++v)
        {
            playing_[v] = std::clamp(voices_[v]->update(), 0, voices_[v]->max_points());
            for (int p = 0; p < playing_[v]; ++p)
                heard_[heard++] = output(first + static_cast<std::size_t>(p));
            first += static_cast<std::size_t>(voices_[v]->max_points());
        }
        const std::size_t pending = take_events(count);
        std::size_t next = 0;
        for (int done = 0; done < count;)
        {
            while (next < pending && pending_[next].offset <= done)
            {
                const NoteEvent& event = pending_[next++];
                if (event.instrument < voices_.size())
                    voices_[event.instrument]->play(event.note, event.velocity);
            }
            const int until = next < pending ? pending_[next].offset : count;
            render_voices(done, until - done);
            done = until;
        }
        scene_.render(std::span<const float* const>(heard_.data(), heard), left, right, count);
    }

    // the newest scene designed, set once
    void take_scene()
    {
        const SceneDesign* newest = scene_worker_->take();
        if (newest == design_ || newest == nullptr)
            return;
        design_ = newest;
        scene_.set(design_->room);
        const std::size_t sources = std::min(design_->sources.size(), heard_.size());
        for (std::size_t s = 0; s < sources; ++s)
            scene_.set(s, design_->sources[s]);
    }

    // the notes waiting, at most EVENTS_PER_BLOCK, each at its sample within `count` (the last one if later), in the
    // order of their samples (the order sent among those at one sample)
    std::size_t take_events(int count)
    {
        std::size_t taken = 0;
        while (taken < pending_.size())
        {
            const std::optional<NoteEvent> event = events_.pop();
            if (!event)
                break;
            NoteEvent placed = *event;
            placed.offset = std::clamp(placed.offset, 0, count - 1);
            std::size_t at = taken++;
            for (; at > 0 && pending_[at - 1].offset > placed.offset; --at)
                pending_[at] = pending_[at - 1];
            pending_[at] = placed;
        }
        return taken;
    }

    // `count` samples of every voice from `from`, each point into its output
    void render_voices(int from, int count)
    {
        if (count <= 0)
            return;
        std::size_t first = 0;
        for (std::size_t v = 0; v < voices_.size(); ++v)
        {
            std::array<float*, session::MAX_INSTRUMENT_POINTS> at{};
            for (std::size_t p = 0; p < static_cast<std::size_t>(playing_[v]); ++p)
                at[p] = output(first + p) + from;
            voices_[v]->render(at.data(), count);
            first += static_cast<std::size_t>(voices_[v]->max_points());
        }
    }

    // a point's block: each voice's points after the previous voice's most
    float* output(std::size_t point) { return outputs_.data() + point * static_cast<std::size_t>(block_); }

    std::vector<InstrumentVoice*> voices_;
    std::vector<int> playing_;  // each voice's points this block
    SceneWorker* scene_worker_ = nullptr;
    const SceneDesign* design_ = nullptr;
    RoomScene scene_;
    int block_ = 1;
    std::vector<float> outputs_;       // a block per point
    std::vector<const float*> heard_;  // the points the scene hears this block
    EventQueue<NoteEvent, session::EVENT_CAPACITY> events_;
    std::array<NoteEvent, session::EVENTS_PER_BLOCK> pending_{};
};
} // namespace grms
