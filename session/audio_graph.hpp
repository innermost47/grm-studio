// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What plays the room on the audio thread: each instrument renders one output per point it radiates from
// (session/instrument_voice.hpp), and the room hears every point (scene/room_scene.hpp) on the threads given
// (kit/realtime_workers.hpp). Which instruments play, through which of the scene's sources, and who plays them is a
// roster (models/graph_roster.hpp) the message thread sends while the graph plays (Anthony, 16/12/2026: an instrument
// added or taken away while the room sounds): each instrument keeps its place (its part, its loudest) and its points
// their sources as long as it stays; a place or a source given to another instrument starts afresh (its paths given
// back), and the players who leave let go of every finger. What is sent for the instruments (a part, the sympathy, a
// scene designed) carries the roster it was made for (models/stamped.hpp) and is taken only where it still holds. At
// the start of each block the newest scene designed and each instrument's newest model are taken from their solvers
// (only what changed is set: the room or a source whose revision is new, each source by the thread that hears it); the
// gestures sent since (kit/event_queue.hpp, one queue per thread sending them) are played at their sample of the block,
// each by the player of its instrument (session/instrument_player.hpp), or by the player it names when it is for any of
// their instruments; rendering also stops at the sample a player's finger waits for. The graph counts the samples it
// plays: the players' time. After each stretch rendered, the modes the room's air couples between instruments exchange
// (session/sympathy/air_sympathy.hpp), the newest design taken at the start of a block. The song's clock
// (session/transport.hpp) advances block after block; each instrument's part (session/parts/part_playback.hpp), the
// newest set taken at the start of a block, adds its gestures at their samples, after those played live at the same
// sample, played by the same player; the players are told where the clock is, for the parts they read along it. The
// loudest each instrument radiated since it was last asked is kept for the interface (the sum of its points: its
// pressure at 1 m). Nothing is allocated, locked or solved while it plays: prepare() sizes everything, off the audio
// thread; the graph's own queues are made with it.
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

#include "constants/room_tail.hpp"
#include "constants/session.hpp"
#include "kit/event_queue.hpp"
#include "kit/mailbox.hpp"
#include "kit/realtime_workers.hpp"
#include "kit/solver_worker.hpp"
#include "models/clock_block.hpp"
#include "models/compiled_part.hpp"
#include "models/gesture.hpp"
#include "models/graph_roster.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/shoebox_room.hpp"
#include "models/stamped.hpp"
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

    // off the audio thread: up to `places` instruments at once, their points through up to `sources` sources of the
    // scene, heard in `designer`'s room as `scene` designs it (or in any room it becomes, up to the largest one
    // allowed, room_tail::LARGEST_ROOM: nothing is allocated again when the room changes), along `paths` paths in
    // all at most (each source along its direct path at least; twice as many ready, for those fading out while
    // others fade in), `max_block` samples at a time at most; `workers` (none: the audio thread alone) hear the
    // sources with the audio thread. The worker and the threads outlive the graph's use; nothing plays until a
    // roster is sent
    void prepare(const SceneDesigner& designer, std::size_t places, std::size_t sources, SceneWorker& scene,
                 std::size_t paths, int max_block, RealtimeWorkers* workers = nullptr)
    {
        clock_ = 0;
        samples_played_.store(0, std::memory_order_relaxed);
        sample_rate_ = designer.sample_rate();
        scene_worker_ = &scene;
        block_ = std::max(1, max_block);
        const ShoeboxRoom largest{room_tail::LARGEST_ROOM};
        scene_.prepare(designer.sample_rate(), designer.air(), sources,
                       std::min(paths, SceneDesigner::max_paths(largest, designer.air())), 2 * std::max(paths, sources),
                       SceneDesigner::max_delay(largest, designer.air()), block_);
        scene_.use(workers);
        outputs_.assign(sources * static_cast<std::size_t>(block_), 0.0f);
        heard_.assign(sources, nullptr);
        source_voice_.assign(sources, nullptr);
        next_source_voice_.assign(sources, nullptr);
        source_assigned_.assign(sources, 0);
        sources_set_.assign(sources, 0);
        playing_.assign(places, 0);
        radiated_ = std::vector<std::atomic<float>>(places);
        place_voice_.assign(places, nullptr);
        next_place_voice_.assign(places, nullptr);
        assigned_.assign(places, 0);
        parts_.clear();
        part_boxes_.clear();
        for (std::size_t k = 0; k < places; ++k)
        {
            parts_.emplace_back(k);
            part_boxes_.push_back(std::make_unique<Mailbox<Stamped<CompiledPart>>>());
        }
        roster_ = nullptr;
        roster_taken_.store(0, std::memory_order_relaxed);
        posted_ = 0;
        design_ = nullptr;
        room_set_ = 0;
        sympathy_ = nullptr;
    }

    // off the audio thread: `voices` played in this order, each at its place, their points through the sources in the
    // same order (as scene/instrument_points.hpp lays them), by `players` (each instrument by one at most: one no
    // player plays is silent); the rest as above. The voices and the players outlive the graph's use
    void prepare(const SceneDesigner& designer, std::vector<InstrumentVoice*> voices,
                 std::vector<InstrumentPlayer*> players, SceneWorker& scene, std::size_t paths, int max_block,
                 RealtimeWorkers* workers = nullptr)
    {
        GraphRoster roster;
        std::size_t sources = 0;
        for (std::size_t v = 0; v < voices.size(); ++v)
        {
            GraphRoster::Instrument instrument;
            instrument.voice = voices[v];
            instrument.place = v;
            for (int p = 0; p < voices[v]->max_points(); ++p)
                instrument.sources.push_back(sources++);
            roster.instruments.push_back(std::move(instrument));
        }
        for (std::size_t p = 0; p < players.size(); ++p)
        {
            const std::vector<std::size_t>& played = players[p]->instruments();
            for (std::size_t i = 0; i < played.size(); ++i)
                if (played[i] < roster.instruments.size())
                {
                    roster.instruments[played[i]].player = p;
                    roster.instruments[played[i]].index = i;
                }
        }
        roster.voices = std::move(voices);
        roster.players = std::move(players);
        prepare(designer, roster.instruments.size(), sources, scene, paths, max_block, workers);
        set_roster(std::move(roster));
    }

    // message thread: the instruments played from the next block on, a revision after the last one sent
    void set_roster(GraphRoster roster)
    {
        if (roster.instruments.size() > parts_.size() || roster.voices.size() != roster.instruments.size())
            throw std::invalid_argument("a roster of more instruments than the graph has places, or voices missing");
        for (const GraphRoster::Instrument& instrument : roster.instruments)
        {
            if (instrument.voice == nullptr || instrument.place >= parts_.size())
                throw std::invalid_argument("an instrument of the roster has no voice or no place in the graph");
            if (instrument.voice->max_points() < 0 ||
                instrument.voice->max_points() > static_cast<int>(session::MAX_INSTRUMENT_POINTS) ||
                instrument.sources.size() < static_cast<std::size_t>(instrument.voice->max_points()))
                throw std::invalid_argument("an instrument of the roster has too many points or too few sources");
            for (const std::size_t source : instrument.sources)
                if (source >= heard_.size())
                    throw std::invalid_argument("an instrument of the roster sounds through no source of the scene");
        }
        roster.revision = ++posted_;
        roster_box_.post(std::make_unique<GraphRoster>(std::move(roster)));
    }

    // message thread: the revision of the last roster sent (what is sent now is made for it)
    std::uint64_t posted() const { return posted_; }

    // any thread: the revision of the roster the audio thread plays (the instruments of older ones no longer used)
    std::uint64_t roster_taken() const { return roster_taken_.load(std::memory_order_acquire); }

    // a gesture for the next block, from one thread per `producer` (below session::GESTURE_PRODUCERS: the message thread
    // 0, a MIDI input 1), never the audio one; false when too many wait (it is dropped)
    bool play(const Gesture& event, std::size_t producer = 0) { return events_->at(producer).push(event); }

    // message thread: the modes the room's air couples between the instruments of the last roster sent, from the next
    // block on
    void set_sympathy(const SympathyDesign& design)
    {
        sympathy_box_.post(std::make_unique<Stamped<SympathyDesign>>(Stamped<SympathyDesign>{posted_, design}));
    }

    // message thread: the part the instrument at `place` plays from the next block on (an empty one: none)
    void set_part(std::size_t place, const CompiledPart& part)
    {
        if (place < part_boxes_.size())
            part_boxes_[place]->post(std::make_unique<Stamped<CompiledPart>>(Stamped<CompiledPart>{posted_, part}));
    }

    // the song's clock: played, paused, stopped and its tempo set from any thread
    Transport& transport() { return transport_; }

    // any thread: the samples played so far (the clock touches are told on: models/played_touch.hpp)
    std::int64_t samples_played() const { return samples_played_.load(std::memory_order_relaxed); }

    // the paths the scene plays now, in all (read off the audio thread only while it does not play: tests)
    std::size_t paths_playing() const { return scene_.paths_playing(); }

    // any thread but the audio one: the loudest the instrument at `place` radiated since it was last asked (full scale
    // at 1 m)
    float radiated(std::size_t place) { return place < radiated_.size() ? radiated_[place].exchange(0.0f) : 0.0f; }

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
        if (roster_ != nullptr)
            for (InstrumentVoice* voice : roster_->voices)
                voice->silence();
        scene_.silence();
    }

private:
    // a block of up to block_ samples, added into each ear
    void process_block(float* left, float* right, int count)
    {
        take_roster();
        take_scene();
        std::fill(heard_.begin(), heard_.end(), nullptr);
        const std::size_t instruments = roster_ != nullptr ? roster_->instruments.size() : 0;
        for (std::size_t i = 0; i < instruments; ++i)
        {
            const GraphRoster::Instrument& instrument = roster_->instruments[i];
            playing_[i] = std::clamp(instrument.voice->update(), 0, instrument.voice->max_points());
            for (std::size_t p = 0; p < static_cast<std::size_t>(playing_[i]); ++p)
                heard_[instrument.sources[p]] = output(instrument.sources[p]);
        }
        for (InstrumentPlayer* player : players())
            player->update();
        take_sympathy();
        std::size_t pending = take_events(count);
        pending = take_parts(count, pending);
        std::size_t next = 0;
        for (int done = 0; done < count;)
        {
            const std::int64_t now = clock_ + done;
            while (next < pending && pending_[next].offset <= done)
                dispatch(pending_[next++], now);
            int until = next < pending ? pending_[next].offset : count;
            for (InstrumentPlayer* player : players())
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
                AirSympathy::exchange(sympathy_->value, roster_->voices, (until - done) / sample_rate_);
            done = until;
        }
        clock_ += count;
        samples_played_.store(clock_, std::memory_order_relaxed);
        keep_radiated(count);
        scene_.render(std::span<const float* const>(heard_.data(), heard_.size()), left, right, count);
    }

    std::span<InstrumentPlayer* const> players() const
    {
        return roster_ != nullptr ? std::span<InstrumentPlayer* const>(roster_->players)
                                  : std::span<InstrumentPlayer* const>();
    }

    // the newest roster, set once: the players who leave let go; a place or a source that changes instrument starts
    // afresh
    void take_roster()
    {
        const GraphRoster* newest = roster_box_.take();
        if (newest == nullptr || newest == roster_)
            return;
        if (roster_ != nullptr)
            for (InstrumentPlayer* player : roster_->players)
                if (std::find(newest->players.begin(), newest->players.end(), player) == newest->players.end())
                    player->let_go(clock_);
        std::fill(next_place_voice_.begin(), next_place_voice_.end(), nullptr);
        std::fill(next_source_voice_.begin(), next_source_voice_.end(), nullptr);
        for (const GraphRoster::Instrument& instrument : newest->instruments)
        {
            next_place_voice_[instrument.place] = instrument.voice;
            for (const std::size_t source : instrument.sources)
                next_source_voice_[source] = instrument.voice;
        }
        for (std::size_t k = 0; k < place_voice_.size(); ++k)
            if (next_place_voice_[k] != place_voice_[k])
            {
                parts_[k] = PartPlayback(k);
                assigned_[k] = newest->revision;
                radiated_[k].store(0.0f, std::memory_order_relaxed);
                place_voice_[k] = next_place_voice_[k];
            }
        for (std::size_t s = 0; s < source_voice_.size(); ++s)
            if (next_source_voice_[s] != source_voice_[s])
            {
                scene_.clear(s);
                sources_set_[s] = 0;
                source_assigned_[s] = newest->revision;
                source_voice_[s] = next_source_voice_[s];
            }
        roster_ = newest;
        sympathy_ = nullptr; // made for the instruments as they were numbered
        design_ = nullptr;   // the newest design looked at again, for the sources that start afresh
        roster_taken_.store(newest->revision, std::memory_order_release);
    }

    // whether what was made for roster `made_for` holds for a place or source given its instrument at `assigned`
    bool holds(std::uint64_t made_for, std::uint64_t assigned) const
    {
        return roster_ != nullptr && made_for >= assigned && made_for <= roster_->revision;
    }

    // the newest sympathy, when it was made for the instruments as the graph numbers them now
    void take_sympathy()
    {
        const Stamped<SympathyDesign>* newest = sympathy_box_.take();
        if (newest != nullptr && roster_ != nullptr && newest->roster == roster_->revision)
            sympathy_ = newest;
    }

    // a gesture to the player of its instrument (in that player's order), or to the player it names
    void dispatch(const Gesture& event, std::int64_t now)
    {
        if (roster_ == nullptr)
            return;
        if (event.instrument == ANY_INSTRUMENT)
        {
            if (event.player < roster_->players.size())
                roster_->players[event.player]->play(event, std::nullopt, now);
        }
        else if (event.instrument < roster_->instruments.size())
        {
            const GraphRoster::Instrument& instrument = roster_->instruments[event.instrument];
            if (instrument.player && *instrument.player < roster_->players.size())
                roster_->players[*instrument.player]->play(event, instrument.index, now);
        }
    }

    // the newest scene designed, each source's design set once, where it still holds (a design without places: in
    // the order of the sources, as prepared)
    void take_scene()
    {
        const SceneDesign* newest = scene_worker_->take();
        if (newest == design_ || newest == nullptr)
            return;
        const bool placed = !newest->places.empty();
        if (placed && (roster_ == nullptr || newest->roster > roster_->revision))
            return; // made for a roster not taken yet: looked at again next block
        design_ = newest;
        if (design_->room_revision == 0 || design_->room_revision != room_set_)
            scene_.set(design_->room);
        room_set_ = design_->room_revision;
        for (std::size_t s = 0; s < design_->sources.size(); ++s)
        {
            const std::size_t source = placed ? (s < design_->places.size() ? design_->places[s] : heard_.size()) : s;
            if (source >= heard_.size() || (placed && !holds(design_->roster, source_assigned_[source])))
                continue;
            const std::uint64_t revision = s < design_->source_revisions.size() ? design_->source_revisions[s] : 0;
            if (revision == 0 || revision != sources_set_[source])
                scene_.stage(source, design_->sources[s]); // the design lives until the next one is taken
            sources_set_[source] = revision;
        }
    }

    // each instrument's loudest sum of its points over this block, kept at its place until asked
    void keep_radiated(int count)
    {
        const std::size_t instruments = roster_ != nullptr ? roster_->instruments.size() : 0;
        for (std::size_t i = 0; i < instruments; ++i)
        {
            const GraphRoster::Instrument& instrument = roster_->instruments[i];
            float peak = 0.0f;
            for (int n = 0; n < count; ++n)
            {
                float sum = 0.0f;
                for (std::size_t p = 0; p < static_cast<std::size_t>(playing_[i]); ++p)
                    sum += output(instrument.sources[p])[n];
                peak = std::max(peak, std::fabs(sum));
            }
            std::atomic<float>& kept_at = radiated_[instrument.place];
            float kept = kept_at.load(std::memory_order_relaxed);
            while (peak > kept && !kept_at.compare_exchange_weak(kept, peak, std::memory_order_relaxed))
            {
            }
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

    // each instrument's part's gestures of this block (its newest part, where it holds), after the ones waiting
    // (`pending` of them), each at its sample, for the instrument as the roster numbers it
    std::size_t take_parts(int count, std::size_t pending)
    {
        const ClockBlock block = transport_.advance(sample_rate_, count);
        for (InstrumentPlayer* player : players())
            player->follow(block, clock_);
        const std::size_t instruments = roster_ != nullptr ? roster_->instruments.size() : 0;
        for (std::size_t i = 0; i < instruments; ++i)
        {
            const std::size_t k = roster_->instruments[i].place;
            const auto emit = [&](int sample, const Gesture& gesture) {
                Gesture placed = gesture;
                placed.offset = sample;
                placed.instrument = i;
                place(placed, pending);
            };
            const Stamped<CompiledPart>* newest = part_boxes_[k]->take();
            if (newest != nullptr && &newest->value != parts_[k].part() && holds(newest->roster, assigned_[k]))
                parts_[k].set(&newest->value, emit);
            parts_[k].gather(block, count, emit);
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

    // `count` samples of every instrument from `from`, each point into its source's block
    void render_voices(int from, int count)
    {
        if (count <= 0 || roster_ == nullptr)
            return;
        for (std::size_t i = 0; i < roster_->instruments.size(); ++i)
        {
            const GraphRoster::Instrument& instrument = roster_->instruments[i];
            std::array<float*, session::MAX_INSTRUMENT_POINTS> at{};
            for (std::size_t p = 0; p < static_cast<std::size_t>(playing_[i]); ++p)
                at[p] = output(instrument.sources[p]) + from;
            instrument.voice->render(at.data(), count);
        }
    }

    // a source's block
    float* output(std::size_t source) { return outputs_.data() + source * static_cast<std::size_t>(block_); }

    Mailbox<GraphRoster> roster_box_;
    const GraphRoster* roster_ = nullptr;            // the roster played
    std::atomic<std::uint64_t> roster_taken_{0};     // its revision, for the other threads
    std::uint64_t posted_ = 0;                       // message thread: the last revision sent
    std::int64_t clock_ = 0;                         // samples played
    std::atomic<std::int64_t> samples_played_{0};    // clock_, for the other threads
    double sample_rate_ = 1.0;
    Mailbox<Stamped<SympathyDesign>> sympathy_box_;
    const Stamped<SympathyDesign>* sympathy_ = nullptr;
    Transport transport_;
    // by place
    std::vector<PartPlayback> parts_;
    std::vector<std::unique_ptr<Mailbox<Stamped<CompiledPart>>>> part_boxes_; // each place's newest part
    std::vector<std::atomic<float>> radiated_;                                // each place's loudest, until asked
    std::vector<const InstrumentVoice*> place_voice_, next_place_voice_;
    std::vector<std::uint64_t> assigned_; // the roster that gave each place its instrument
    // by instrument of the roster
    std::vector<int> playing_; // its points this block
    // by source of the scene
    std::vector<const InstrumentVoice*> source_voice_, next_source_voice_;
    std::vector<std::uint64_t> source_assigned_; // the roster that gave each source its instrument
    std::vector<std::uint64_t> sources_set_;     // the design revisions set (0: none)
    std::vector<float> outputs_;                 // a block per source
    std::vector<const float*> heard_;            // the sources the scene hears this block (null: none)
    SceneWorker* scene_worker_ = nullptr;
    const SceneDesign* design_ = nullptr;
    std::uint64_t room_set_ = 0; // the room's design revision set (0: none, or a design without revisions)
    RoomScene scene_;
    int block_ = 1;
    using GestureQueues = std::array<EventQueue<Gesture, session::GESTURE_CAPACITY>, session::GESTURE_PRODUCERS>;
    // on the heap, as the gestures waiting: a graph is too big for a thread's stack otherwise
    std::unique_ptr<GestureQueues> events_ = std::make_unique<GestureQueues>();
    std::vector<Gesture> pending_ = std::vector<Gesture>(session::GESTURES_PER_BLOCK);
};
} // namespace grms
