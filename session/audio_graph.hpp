// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What plays the room on the audio thread: each instrument renders one output per point it radiates from
// (session/instrument_voice.hpp), and the room hears every point (scene/room_scene.hpp) on the threads given
// (kit/realtime_workers.hpp). At the start of each block the newest scene designed and each instrument's newest model
// are taken from their solvers (only what changed is set: the room or a source whose revision is new, each source by
// the thread that hears it); the gestures sent since (kit/event_queue.hpp, one queue per thread sending them) are
// played at their sample of the block, each by the player of its instrument (session/instrument_player.hpp), or by
// the player it names when it is for any of their instruments; rendering also stops at the sample a player's finger
// waits for. The graph counts the samples it plays: the players' time. After each stretch rendered, the modes the
// room's air couples between instruments exchange (session/sympathy/air_sympathy.hpp), the newest design taken at the
// start of a block. The song's clock (session/transport.hpp) advances block after block; each instrument's part
// (session/parts/part_playback.hpp), the newest set taken at the start of a block, adds its gestures at their samples,
// after those played live at the same sample, played by the same player. The loudest each instrument radiated since it was last asked is kept for the
// interface (the sum of its points: its pressure at 1 m).
// Nothing is allocated, locked or solved while it plays: prepare() sizes everything, off the audio thread; the
// graph's own queues are made with it.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include "constants/session.hpp"
#include "kit/event_queue.hpp"
#include "kit/mailbox.hpp"
#include "kit/realtime_workers.hpp"
#include "kit/solver_worker.hpp"
#include "models/clock_block.hpp"
#include "models/compiled_part.hpp"
#include "models/gesture.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/sympathy_design.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/parts/part_playback.hpp"
#include "session/sympathy/air_sympathy.hpp"
#include "session/transport.hpp"

namespace grms
{
class AudioGraph
{
public:
    using SceneWorker = SolverWorker<SceneRequest, SceneDesign>;

    // off the audio thread: `voices` played in this order, their points the scene's sources in the same order (as
    // scene/instrument_points.hpp lays them), by `players` (each instrument by one at most: one no player plays is
    // silent), heard in `designer`'s room as `scene` designs it, along `paths` paths per point at most, `max_block`
    // samples at a time at most; `workers` (none: the audio thread alone) hear the points with the audio thread. The
    // voices, the players, the worker and the threads outlive the graph's use
    void prepare(const SceneDesigner& designer, std::vector<InstrumentVoice*> voices,
                 std::vector<InstrumentPlayer*> players, SceneWorker& scene, std::size_t paths, int max_block,
                 RealtimeWorkers* workers = nullptr)
    {
        voices_ = std::move(voices);
        players_ = std::move(players);
        played_by_.assign(voices_.size(), {});
        for (std::size_t p = 0; p < players_.size(); ++p)
        {
            const std::vector<std::size_t>& played = players_[p]->instruments();
            for (std::size_t i = 0; i < played.size(); ++i)
                if (played[i] < voices_.size())
                    played_by_[played[i]] = {p, i};
        }
        clock_ = 0;
        samples_played_.store(0, std::memory_order_relaxed);
        sample_rate_ = designer.sample_rate();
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
        radiated_ = std::vector<std::atomic<float>>(voices_.size());
        parts_.clear();
        part_boxes_.clear();
        for (std::size_t v = 0; v < voices_.size(); ++v)
        {
            parts_.emplace_back(v);
            part_boxes_.push_back(std::make_unique<Mailbox<CompiledPart>>());
        }
        design_ = nullptr;
        room_set_ = 0;
        sources_set_.assign(points, 0);
    }

    // a gesture for the next block, from one thread per `producer` (below session::GESTURE_PRODUCERS: the message thread
    // 0, a MIDI input 1), never the audio one; false when too many wait (it is dropped)
    bool play(const Gesture& event, std::size_t producer = 0) { return events_->at(producer).push(event); }

    // message thread: the modes the room's air couples between the instruments, from the next block on
    void set_sympathy(const SympathyDesign& design) { sympathy_box_.post(std::make_unique<SympathyDesign>(design)); }

    // message thread: the part `instrument` plays from the next block on (an empty one: none)
    void set_part(std::size_t instrument, const CompiledPart& part)
    {
        if (instrument < part_boxes_.size())
            part_boxes_[instrument]->post(std::make_unique<CompiledPart>(part));
    }

    // the song's clock: played, paused, stopped and its tempo set from any thread
    Transport& transport() { return transport_; }

    // any thread: the samples played so far (the clock touches are told on: models/played_touch.hpp)
    std::int64_t samples_played() const { return samples_played_.load(std::memory_order_relaxed); }

    // any thread but the audio one: the loudest an instrument radiated since it was last asked (full scale at 1 m)
    float radiated(std::size_t voice) { return voice < radiated_.size() ? radiated_[voice].exchange(0.0f) : 0.0f; }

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
        for (InstrumentPlayer* player : players_)
            player->update();
        sympathy_ = sympathy_box_.take();
        std::size_t pending = take_events(count);
        pending = take_parts(count, pending);
        std::size_t next = 0;
        for (int done = 0; done < count;)
        {
            const std::int64_t now = clock_ + done;
            while (next < pending && pending_[next].offset <= done)
                dispatch(pending_[next++], now);
            int until = next < pending ? pending_[next].offset : count;
            for (InstrumentPlayer* player : players_)
            {
                while (const std::optional<std::int64_t> due = player->next_due())
                {
                    if (*due > now)
                    {
                        until = static_cast<int>(std::min<std::int64_t>(until, done + (*due - now)));
                        break;
                    }
                    player->run_due(now);
                }
            }
            render_voices(done, until - done);
            if (sympathy_ != nullptr && until > done)
                AirSympathy::exchange(*sympathy_, voices_, (until - done) / sample_rate_);
            done = until;
        }
        clock_ += count;
        samples_played_.store(clock_, std::memory_order_relaxed);
        keep_radiated(count);
        scene_.render(std::span<const float* const>(heard_.data(), heard), left, right, count);
    }

    // a gesture to the player of its instrument (in that player's order), or to the player it names
    void dispatch(const Gesture& event, std::int64_t now)
    {
        if (event.instrument == ANY_INSTRUMENT)
        {
            if (event.player < players_.size())
                players_[event.player]->play(event, std::nullopt, now);
        }
        else if (event.instrument < played_by_.size())
            if (const std::optional<PlayedBy>& by = played_by_[event.instrument])
                players_[by->player]->play(event, by->index, now);
    }

    // the newest scene designed, set once
    void take_scene()
    {
        const SceneDesign* newest = scene_worker_->take();
        if (newest == design_ || newest == nullptr)
            return;
        design_ = newest;
        if (design_->room_revision == 0 || design_->room_revision != room_set_)
            scene_.set(design_->room);
        room_set_ = design_->room_revision;
        const std::size_t sources = std::min(design_->sources.size(), heard_.size());
        for (std::size_t s = 0; s < sources; ++s)
        {
            const std::uint64_t revision = s < design_->source_revisions.size() ? design_->source_revisions[s] : 0;
            if (revision == 0 || revision != sources_set_[s])
                scene_.stage(s, design_->sources[s]); // the design lives until the next one is taken
            sources_set_[s] = revision;
        }
    }

    // each voice's loudest sum of its points over this block, kept until asked
    void keep_radiated(int count)
    {
        std::size_t first = 0;
        for (std::size_t v = 0; v < voices_.size(); ++v)
        {
            float peak = 0.0f;
            for (int n = 0; n < count; ++n)
            {
                float sum = 0.0f;
                for (std::size_t p = 0; p < static_cast<std::size_t>(playing_[v]); ++p)
                    sum += output(first + p)[n];
                peak = std::max(peak, std::fabs(sum));
            }
            float kept = radiated_[v].load(std::memory_order_relaxed);
            while (peak > kept && !radiated_[v].compare_exchange_weak(kept, peak, std::memory_order_relaxed))
            {
            }
            first += static_cast<std::size_t>(voices_[v]->max_points());
        }
    }

    // the gestures waiting, at most GESTURES_PER_BLOCK, each at its sample within `count` (the last one if later), in the
    // order of their samples (among those at one sample: by producer, then in the order sent)
    std::size_t take_events(int count)
    {
        std::size_t taken = 0;
        for (auto& queue : *events_)
            while (taken < pending_.size())
            {
                const std::optional<Gesture> event = queue.pop();
                if (!event)
                    break;
                Gesture placed = *event;
                placed.offset = std::clamp(placed.offset, 0, count - 1);
                place(placed, taken);
            }
        return taken;
    }

    // each part's gestures of this block, after the ones waiting (`pending` of them), each at its sample
    std::size_t take_parts(int count, std::size_t pending)
    {
        const ClockBlock block = transport_.advance(sample_rate_, count);
        const auto emit = [&](int sample, const Gesture& gesture) {
            Gesture placed = gesture;
            placed.offset = sample;
            place(placed, pending);
        };
        for (std::size_t v = 0; v < parts_.size(); ++v)
        {
            const CompiledPart* newest = part_boxes_[v]->take();
            if (newest != parts_[v].part())
                parts_[v].set(newest, emit);
            parts_[v].gather(block, count, emit);
        }
        return pending;
    }

    // `gesture` among the `taken` waiting, after those at its sample or before (dropped when they are too many)
    void place(const Gesture& gesture, std::size_t& taken)
    {
        if (taken >= pending_.size())
            return;
        std::size_t at = taken++;
        for (; at > 0 && pending_[at - 1].offset > gesture.offset; --at)
            pending_[at] = pending_[at - 1];
        pending_[at] = gesture;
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

    // who plays an instrument, and which of theirs it is
    struct PlayedBy
    {
        std::size_t player;
        std::size_t index;
    };

    std::vector<InstrumentVoice*> voices_;
    std::vector<InstrumentPlayer*> players_;
    std::vector<std::optional<PlayedBy>> played_by_;
    std::int64_t clock_ = 0; // samples played
    std::atomic<std::int64_t> samples_played_{0}; // clock_, for the other threads
    double sample_rate_ = 1.0;
    Mailbox<SympathyDesign> sympathy_box_;
    Transport transport_;
    std::vector<PartPlayback> parts_;                              // each instrument's
    std::vector<std::unique_ptr<Mailbox<CompiledPart>>> part_boxes_; // each instrument's newest part
    const SympathyDesign* sympathy_ = nullptr;
    std::vector<int> playing_;  // each voice's points this block
    SceneWorker* scene_worker_ = nullptr;
    const SceneDesign* design_ = nullptr;
    std::uint64_t room_set_ = 0;              // the revisions set (0: none, or a design without revisions)
    std::vector<std::uint64_t> sources_set_;
    RoomScene scene_;
    int block_ = 1;
    std::vector<float> outputs_;       // a block per point
    std::vector<const float*> heard_;  // the points the scene hears this block
    using GestureQueues = std::array<EventQueue<Gesture, session::GESTURE_CAPACITY>, session::GESTURE_PRODUCERS>;
    // on the heap, as the gestures waiting: a graph is too big for a thread's stack otherwise
    std::unique_ptr<GestureQueues> events_ = std::make_unique<GestureQueues>();
    std::vector<std::atomic<float>> radiated_; // each voice's loudest, until asked
    std::vector<Gesture> pending_ = std::vector<Gesture>(session::GESTURES_PER_BLOCK);
};
} // namespace grms
