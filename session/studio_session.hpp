// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A session of the studio, on the message thread: the room and its instruments, the listener, and what plays them on
// the audio thread (session/audio_graph.hpp). Opening it takes a second or two, off the message thread: the head
// read, the room designed, the machine measured (scene/cost_probe.hpp), each hand pan solved, then the scene designed
// within the share of each block left to it. Each player of the setup plays the hand pans that name them
// (session/players/handpan_performer.hpp), knowing where each field stands. Moving the listener or an instrument asks
// the scene solver again, tells the players where the fields went and designs again the sympathy of the instruments
// through the room's air (session/sympathy/air_sympathy.hpp); the audio thread takes them at its next block. Each hand
// pan plays its parts as the conductor's sections say (session/conductor/song_compiler.hpp), the piece or one section
// looped while it is composed (models/listening.hpp), along the song's clock (session/transport.hpp). The audio thread is stopped before the session is destroyed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "constants/handpan/sound.hpp"
#include "instruments/handpan/part_rehearsal.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "kit/realtime_workers.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "models/compiled_part.hpp"
#include "models/composition.hpp"
#include "models/conductor.hpp"
#include "models/hand.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/rehearsed_pan.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listening.hpp"
#include "models/machine_costs.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/resonance.hpp"
#include "models/touch_target.hpp"
#include "models/gesture.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/scene_time.hpp"
#include "models/studio_setup.hpp"
#include "scene/cost_probe.hpp"
#include "scene/instrument_points.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "session/audio_graph.hpp"
#include "session/composition_history.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/conductor/song_compiler.hpp"
#include "session/players/handpan_performer.hpp"
#include "session/sympathy/air_sympathy.hpp"
#include "session/players/handpan_targets.hpp"
#include "session/voices/handpan_voice.hpp"

namespace grms
{
class StudioSession
{
public:
    // the heads under `heads` (HeadFiles); `on_helper_start` runs first on each helper thread (its priority)
    StudioSession(const std::filesystem::path& heads, StudioSetup setup, std::function<void()> on_helper_start = {})
        : setup_(std::move(setup)), head_(read_head(heads, setup_)),
          designer_(head_, setup_.project.room, setup_.project.air, setup_.sample_rate),
          costs_(CostProbe::measure(designer_, setup_.block, setup_.threads)),
          workers_(setup_.threads > 1 ? setup_.threads - 1 : 0, 0.0, std::move(on_helper_start)),
          scene_solver_(HeadFiles(heads)),
          scene_worker_(scene_solver_)
    {
        std::vector<InstrumentVoice*> voices;
        for (const handpan::PlacedHandPan& placed : setup_.project.hand_pans)
        {
            if (placed.player >= setup_.project.players.size())
                throw std::invalid_argument("a hand pan of the session is played by no player of it");
            auto voice = std::make_unique<HandpanVoice>();
            voice->request({placed.settings, setup_.sample_rate});
            voices.push_back(voice.get());
            hand_pans_.push_back(std::move(voice));
        }
        for (const std::unique_ptr<HandpanVoice>& voice : hand_pans_)
        {
            voice->wait_idle();
            if (voice->model() == nullptr)
                throw std::runtime_error("a hand pan of the session could not be solved");
        }
        std::vector<InstrumentPlayer*> players;
        for (std::size_t p = 0; p < setup_.project.players.size(); ++p)
        {
            std::vector<std::size_t> played;
            std::vector<HandpanVoice*> pans;
            for (std::size_t i = 0; i < setup_.project.hand_pans.size(); ++i)
                if (setup_.project.hand_pans[i].player == p)
                {
                    played.push_back(i);
                    pans.push_back(hand_pans_[i].get());
                }
            if (pans.size() > static_cast<std::size_t>(handpan::MAX_PANS_PER_PLAYER))
                throw std::invalid_argument("a player of the session plays more hand pans than two hands can");
            performers_.push_back(std::make_unique<HandpanPerformer>(played, pans, setup_.project.players[p]));
            players.push_back(performers_.back().get());
        }
        for (std::size_t p = 0; p < performers_.size(); ++p)
            tell_reach(p);
        graph_.prepare(designer_, std::move(voices), std::move(players), scene_worker_, setup_.path_budget,
                       setup_.block, &workers_);
        design_sympathy();
        request_scene();
        graph_.transport().set_tempo(setup_.project.tempo);
        play_piece();
    }

    StudioSession(const StudioSession&) = delete;
    StudioSession& operator=(const StudioSession&) = delete;

    // what the sound card's callback runs (on the audio thread)
    AudioGraph& graph() { return graph_; }

    const StudioSetup& setup() const { return setup_; }
    const MachineCosts& costs() const { return costs_; }

    // a gesture for the next block, from one thread per producer (session/audio_graph.hpp)
    bool play(const Gesture& event, std::size_t producer = 0) { return graph_.play(event, producer); }

    // the gestures `player` could not play since it was last asked (two hands have their limits)
    std::uint64_t refused(std::size_t player) { return player < performers_.size() ? performers_[player]->refused() : 0; }

    std::size_t player_count() const { return performers_.size(); }

    // one thread but the audio one: the oldest touch `player`'s hands played (or that they refused) not yet read
    std::optional<PlayedTouch> played(std::size_t player)
    {
        return player < performers_.size() ? performers_[player]->played() : std::nullopt;
    }

    // who `player` is, from the next block on
    void set_player(std::size_t player, const PlayerHands& hands)
    {
        setup_.project.players.at(player) = hands;
        performers_.at(player)->set_hands(hands);
    }

    // the piece the conductor directs, every instrument playing it from the next block on
    void set_conductor(const Conductor& conductor)
    {
        const Composition before = composition();
        setup_.project.conductor = conductor;
        play_piece();
        history_.changed(before, composition());
    }

    // the conductor changed by moving, adding or removing sections: the section listened to is now `listened` (the
    // same section where it went, the clock left where it is; Listening::PIECE: the piece again)
    void set_conductor(const Conductor& conductor, int listened)
    {
        const Composition before = composition();
        setup_.project.conductor = conductor;
        listening_.section = listened;
        play_piece();
        history_.changed(before, composition());
    }

    // what is composed: the conductor and every hand pan's parts
    Composition composition() const
    {
        Composition composition{setup_.project.conductor, {}};
        for (const handpan::PlacedHandPan& pan : setup_.project.hand_pans)
            composition.parts.push_back(pan.parts);
        return composition;
    }

    // what is composed, all of it at once (the parts of the hand pans it names), played from the next block on
    void set_composition(const Composition& composition)
    {
        const Composition before = this->composition();
        compose(composition);
        history_.changed(before, composition);
    }

    // the parts composed for hand pan `instrument`, the piece played with them from the next block on
    void set_parts(std::size_t instrument, const std::vector<handpan::HandPanPart>& parts)
    {
        const Composition before = composition();
        setup_.project.hand_pans.at(instrument).parts = parts;
        play_piece();
        history_.changed(before, composition());
    }

    // every change to what is composed is a step that can be undone, a gesture between these one step however many
    // changes it makes (session/composition_history.hpp)
    void begin_gesture() { history_.begin_gesture(composition()); }
    void end_gesture() { history_.end_gesture(composition()); }
    bool can_undo() const { return history_.can_undo(); }
    bool can_redo() const { return history_.can_redo(); }

    // what was composed before the last step, or after the step last undone; whether there was one
    bool undo() { return step(&CompositionHistory::undo); }
    bool redo() { return step(&CompositionHistory::redo); }

    // what the session plays from the next block on: the piece, or one section looped (all its instruments, or one
    // alone). Entering a section plays it from its start; leaving it leaves the clock at its start in the piece, so
    // that it goes on playing there (models/listening.hpp)
    void listen(const Listening& listening)
    {
        const int left = listening_.section;
        listening_ = listening;
        play_piece();
        if (listening.section == left)
            return;
        const Conductor played = played_conductor();
        const int at = listening.section != Listening::PIECE ? listening.section : left;
        graph_.transport().locate(std::max(0.0, SongCompiler::section_beat(played, SongCompiler::spans(played), at)));
    }

    const Listening& listening() const { return listening_; }

    // the conductor as the session plays it: the user's, or one section of it looped while it is listened to
    Conductor played_conductor() const
    {
        Conductor played = setup_.project.conductor;
        const int section = listening_.section;
        if (section >= 0 && section < static_cast<int>(played.sections.size()))
        {
            played.loop = true;
            played.selected_first = played.selected_last = section;
            Section& looped = played.sections[static_cast<std::size_t>(section)];
            if (listening_.variant >= 0 && listening_.variant < static_cast<int>(looped.variants.size()))
            {
                looped.repeats = 1;
                looped.order = {listening_.variant};
            }
        }
        return played;
    }

    // where hand pan `instrument` is in its part `part` at the beat `beat` of the song's clock, -1 when it does not
    // play that part then
    double part_beat(std::size_t instrument, int part, double beat) const
    {
        const std::vector<handpan::HandPanPart>& parts = setup_.project.hand_pans.at(instrument).parts;
        if (part < 0 || part >= static_cast<int>(parts.size()) || !heard(instrument))
            return -1.0;
        const double length = parts[static_cast<std::size_t>(part)].pattern.length_beats();
        const Conductor played = played_conductor();
        const std::vector<SectionSpan> spans = SongCompiler::spans(played);
        return SongCompiler::part_beat(played, spans, SongCompiler::song_place(played, spans, beat), instrument, part,
                                       length);
    }

    // which hand plays each hit of hand pan `instrument`'s part `part`, as its player plays it where it stands, at the
    // tempo (instruments/handpan/part_rehearsal.hpp): in the section and variant listened to when they play the part,
    // else in the first that play it, its player's other hand pans playing what they play there (when heard); alone
    // and looped when no section plays it. None for a hit refused; all none before the models
    std::vector<std::optional<Hand>> rehearse(std::size_t instrument, int part) const
    {
        const handpan::PlacedHandPan& pan = setup_.project.hand_pans.at(instrument);
        if (part < 0 || part >= static_cast<int>(pan.parts.size()))
            return {};
        const handpan::Pattern& pattern = pan.parts[static_cast<std::size_t>(part)].pattern;
        const PlayerHands& player = setup_.project.players.at(pan.player);
        const std::vector<Section>& sections = setup_.project.conductor.sections;
        int section = Listening::PIECE, variant = 0;
        const auto playing = [&](int s, int v) {
            return s >= 0 && s < static_cast<int>(sections.size()) &&
                   sections[static_cast<std::size_t>(s)].part_of(instrument, v) == part;
        };
        if (playing(listening_.section, std::max(0, listening_.variant)))
        {
            section = listening_.section;
            variant = std::max(0, listening_.variant);
        }
        for (int s = 0; section < 0 && s < static_cast<int>(sections.size()); ++s)
            for (int v = 0; section < 0 && v < sections[static_cast<std::size_t>(s)].variant_count(); ++v)
                if (playing(s, v))
                {
                    section = s;
                    variant = v;
                }
        const std::shared_ptr<const handpan::HandpanModel> model = hand_pan(instrument);
        if (model == nullptr)
            return std::vector<std::optional<Hand>>(pattern.hits.size());
        if (section == Listening::PIECE)
            return handpan::PartRehearsal::hands(pattern, model->sound(), player,
                                                 HandpanTargets::of(model->sound(), pan.pose), setup_.project.tempo);

        Conductor once; // the section once, in the variant that plays the part
        once.sections = {sections[static_cast<std::size_t>(section)]};
        once.sections[0].repeats = 1;
        once.sections[0].order = {variant};
        const std::vector<CompiledPart> songs = SongCompiler::compile(once, compiled_parts());
        std::vector<std::shared_ptr<const handpan::HandpanModel>> models; // alive through the rehearsal
        std::vector<handpan::RehearsedPan> pans;
        std::size_t told = 0;
        for (std::size_t i = 0; i < setup_.project.hand_pans.size(); ++i)
        {
            if (setup_.project.hand_pans[i].player != pan.player || (i != instrument && !heard(i)))
                continue;
            models.push_back(hand_pan(i));
            if (models.back() == nullptr)
                return std::vector<std::optional<Hand>>(pattern.hits.size());
            if (i == instrument)
                told = pans.size();
            pans.push_back({&models.back()->sound(), HandpanTargets::of(models.back()->sound(), setup_.project.hand_pans[i].pose),
                            songs[i]});
        }
        return handpan::PartRehearsal::hands(pans, told, pattern.hits.size(), player, setup_.project.tempo);
    }

    // every instrument playing what the session listens to (the piece or a section looped; the instrument alone heard)
    void play_piece()
    {
        std::vector<CompiledPart> songs = SongCompiler::compile(played_conductor(), compiled_parts());
        for (std::size_t i = 0; i < songs.size(); ++i)
        {
            if (!heard(i))
                songs[i].gestures.clear();
            graph_.set_part(i, songs[i]);
        }
    }

    // the song's clock: played, paused and stopped from any thread
    Transport& transport() { return graph_.transport(); }

    // the piece's tempo (BPM), from the next block on
    void set_tempo(double bpm)
    {
        graph_.transport().set_tempo(bpm);
        setup_.project.tempo = graph_.transport().tempo();
    }

    void move_listener(const Pose& listener)
    {
        setup_.project.listener = listener;
        request_scene();
    }

    void move_instrument(std::size_t instrument, const Pose& pose)
    {
        setup_.project.hand_pans.at(instrument).pose = pose;
        tell_reach(setup_.project.hand_pans[instrument].player);
        design_sympathy();
        request_scene();
    }

    // each instrument where it stands, with the points it radiates from in its own axes
    std::vector<InstrumentPlacement> instruments() const
    {
        std::vector<InstrumentPlacement> placed;
        for (std::size_t i = 0; i < hand_pans_.size(); ++i)
            placed.push_back({setup_.project.hand_pans[i].pose, hand_pans_[i]->points()});
        return placed;
    }

    // the hand pan `instrument` as last solved (null before the first), to draw it
    std::shared_ptr<const handpan::HandpanModel> hand_pan(std::size_t instrument) const
    {
        return instrument < hand_pans_.size() ? hand_pans_[instrument]->model() : nullptr;
    }

    // the last scene designed (null before the first), to draw it
    std::shared_ptr<const SceneDesign> scene() const { return scene_worker_.shown_model(); }

    // blocks until the scene asked for is designed (tests, offline renders)
    void wait_idle() const { scene_worker_.wait_idle(); }

    // why the last scene asked for could not be designed (empty after a success)
    std::optional<std::string> scene_error() const { return scene_worker_.last_error(); }

private:
    // what is composed set, played from the next block on
    void compose(const Composition& composition)
    {
        setup_.project.conductor = composition.conductor;
        for (std::size_t i = 0; i < setup_.project.hand_pans.size() && i < composition.parts.size(); ++i)
            setup_.project.hand_pans[i].parts = composition.parts[i];
        play_piece();
    }

    // a step of the history taken, what it brings back composed (not a step itself)
    bool step(bool (CompositionHistory::*move)(Composition&))
    {
        Composition current = composition();
        if (!(history_.*move)(current))
            return false;
        compose(current);
        return true;
    }

    // each hand pan's parts compiled once, as the song compiler lays them (their lifts not looped)
    std::vector<std::vector<CompiledPart>> compiled_parts() const
    {
        std::vector<std::vector<CompiledPart>> parts(setup_.project.hand_pans.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            for (const handpan::HandPanPart& part : setup_.project.hand_pans[i].parts)
                parts[i].push_back({handpan::PatternCompiler::compile(part.pattern, setup_.project.hand_pans[i].settings.notes,
                                                                      i, false),
                                    part.pattern.length_beats()});
        return parts;
    }

    // whether instrument `instrument` is heard: no instrument alone, or this one
    bool heard(std::size_t instrument) const
    {
        const int solo = listening_.solo;
        return solo < 0 || solo >= static_cast<int>(setup_.project.hand_pans.size()) ||
               static_cast<std::size_t>(solo) == instrument;
    }

    static HrirSet read_head(const std::filesystem::path& heads, const StudioSetup& setup)
    {
        const std::optional<std::filesystem::path> file = HeadFiles(heads).at(setup.project.head, setup.sample_rate);
        if (!file)
            throw std::invalid_argument("the head is not measured at this sample rate");
        return SofaReader::load(*file);
    }

    // where each field of `player`'s hand pans stands, told to them
    void tell_reach(std::size_t player)
    {
        PlayerReach reach;
        for (std::size_t i = 0; i < setup_.project.hand_pans.size(); ++i)
            if (setup_.project.hand_pans[i].player == player)
            {
                const std::shared_ptr<const handpan::HandpanModel> model = hand_pans_[i]->model();
                reach.instruments.push_back(model != nullptr
                                                ? HandpanTargets::of(model->sound(), setup_.project.hand_pans[i].pose)
                                                : std::vector<TouchTarget>{});
            }
        performers_.at(player)->set_reach(reach);
    }

    // the modes the room's air couples between the instruments as they stand now, told to the audio thread
    void design_sympathy()
    {
        std::vector<std::vector<Resonance>> modes;
        for (const std::unique_ptr<HandpanVoice>& voice : hand_pans_)
            modes.push_back(voice->resonances());
        const std::vector<InstrumentPlacement> placed = instruments();
        graph_.set_sympathy(
            AirSympathy::design(placed, modes, AirDensity::of(setup_.project.air), SoundSpeed::of(setup_.project.air)));
    }

    // the scene as it stands now, asked of the scene solver
    void request_scene()
    {
        SceneRequest request{setup_.project.room,
                             setup_.project.air,
                             setup_.project.head,
                             setup_.sample_rate,
                             setup_.project.listener,
                             InstrumentPoints::in_room(instruments()),
                             setup_.path_budget,
                             SceneTime{costs_, setup_.scene_share}};
        scene_worker_.request(request);
    }

    StudioSetup setup_;
    HrirSet head_;
    SceneDesigner designer_; // holds head_
    MachineCosts costs_;
    RealtimeWorkers workers_;
    std::vector<std::unique_ptr<HandpanVoice>> hand_pans_;
    std::vector<std::unique_ptr<HandpanPerformer>> performers_;
    SceneSolver scene_solver_;
    AudioGraph::SceneWorker scene_worker_;
    AudioGraph graph_;
    Listening listening_;
    CompositionHistory history_;
};
} // namespace grms
