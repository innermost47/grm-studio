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
// pan plays its parts as the conductor's sections say (session/conductor/song_compiler.hpp), or one part alone while it
// is composed, along the song's clock (session/transport.hpp). The audio thread is stopped before the session is destroyed.
#pragma once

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
#include "instruments/handpan/pattern_compiler.hpp"
#include "kit/realtime_workers.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "models/compiled_part.hpp"
#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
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
          designer_(head_, setup_.room, setup_.air, setup_.sample_rate),
          costs_(CostProbe::measure(designer_, setup_.block, setup_.threads)),
          workers_(setup_.threads > 1 ? setup_.threads - 1 : 0, 0.0, std::move(on_helper_start)),
          scene_solver_(HeadFiles(heads)),
          scene_worker_(scene_solver_)
    {
        std::vector<InstrumentVoice*> voices;
        for (const handpan::PlacedHandPan& placed : setup_.hand_pans)
        {
            if (placed.player >= setup_.players.size())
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
        for (std::size_t p = 0; p < setup_.players.size(); ++p)
        {
            std::vector<std::size_t> played;
            std::vector<HandpanVoice*> pans;
            for (std::size_t i = 0; i < setup_.hand_pans.size(); ++i)
                if (setup_.hand_pans[i].player == p)
                {
                    played.push_back(i);
                    pans.push_back(hand_pans_[i].get());
                }
            if (pans.size() > static_cast<std::size_t>(handpan::MAX_PANS_PER_PLAYER))
                throw std::invalid_argument("a player of the session plays more hand pans than two hands can");
            performers_.push_back(std::make_unique<HandpanPerformer>(played, pans, setup_.players[p]));
            players.push_back(performers_.back().get());
        }
        for (std::size_t p = 0; p < performers_.size(); ++p)
            tell_reach(p);
        graph_.prepare(designer_, std::move(voices), std::move(players), scene_worker_, setup_.path_budget,
                       setup_.block, &workers_);
        design_sympathy();
        request_scene();
        graph_.transport().set_tempo(setup_.tempo);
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

    // who `player` is, from the next block on
    void set_player(std::size_t player, const PlayerHands& hands)
    {
        setup_.players.at(player) = hands;
        performers_.at(player)->set_hands(hands);
    }

    // the piece the conductor directs, every instrument playing it from the next block on
    void set_conductor(const Conductor& conductor)
    {
        setup_.conductor = conductor;
        play_piece();
    }

    // the parts composed for hand pan `instrument`, the piece played with them from the next block on
    void set_parts(std::size_t instrument, const std::vector<handpan::HandPanPart>& parts)
    {
        setup_.hand_pans.at(instrument).parts = parts;
        play_piece();
    }

    // `pattern` alone, looped on hand pan `instrument` in place of its piece (heard while it is composed), until the
    // piece is set again
    void audition(std::size_t instrument, const handpan::Pattern& pattern)
    {
        const std::vector<int>& notes = setup_.hand_pans.at(instrument).settings.notes;
        graph_.set_part(instrument,
                        {handpan::PatternCompiler::compile(pattern, notes, instrument), pattern.length_beats()});
    }

    // every instrument back to the piece
    void play_piece()
    {
        std::vector<std::vector<CompiledPart>> parts(setup_.hand_pans.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            for (const handpan::HandPanPart& part : setup_.hand_pans[i].parts)
                parts[i].push_back({handpan::PatternCompiler::compile(part.pattern, setup_.hand_pans[i].settings.notes,
                                                                      i, false),
                                    part.pattern.length_beats()});
        const std::vector<CompiledPart> songs = SongCompiler::compile(setup_.conductor, parts);
        for (std::size_t i = 0; i < songs.size(); ++i)
            graph_.set_part(i, songs[i]);
    }

    // the song's clock: played, paused and stopped from any thread
    Transport& transport() { return graph_.transport(); }

    // the piece's tempo (BPM), from the next block on
    void set_tempo(double bpm)
    {
        graph_.transport().set_tempo(bpm);
        setup_.tempo = graph_.transport().tempo();
    }

    void move_listener(const Pose& listener)
    {
        setup_.listener = listener;
        request_scene();
    }

    void move_instrument(std::size_t instrument, const Pose& pose)
    {
        setup_.hand_pans.at(instrument).pose = pose;
        tell_reach(setup_.hand_pans[instrument].player);
        design_sympathy();
        request_scene();
    }

    // each instrument where it stands, with the points it radiates from in its own axes
    std::vector<InstrumentPlacement> instruments() const
    {
        std::vector<InstrumentPlacement> placed;
        for (std::size_t i = 0; i < hand_pans_.size(); ++i)
            placed.push_back({setup_.hand_pans[i].pose, hand_pans_[i]->points()});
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
    static HrirSet read_head(const std::filesystem::path& heads, const StudioSetup& setup)
    {
        const std::optional<std::filesystem::path> file = HeadFiles(heads).at(setup.head, setup.sample_rate);
        if (!file)
            throw std::invalid_argument("the head is not measured at this sample rate");
        return SofaReader::load(*file);
    }

    // where each field of `player`'s hand pans stands, told to them
    void tell_reach(std::size_t player)
    {
        PlayerReach reach;
        for (std::size_t i = 0; i < setup_.hand_pans.size(); ++i)
            if (setup_.hand_pans[i].player == player)
            {
                const std::shared_ptr<const handpan::HandpanModel> model = hand_pans_[i]->model();
                reach.instruments.push_back(model != nullptr
                                                ? HandpanTargets::of(model->sound(), setup_.hand_pans[i].pose)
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
            AirSympathy::design(placed, modes, AirDensity::of(setup_.air), SoundSpeed::of(setup_.air)));
    }

    // the scene as it stands now, asked of the scene solver
    void request_scene()
    {
        SceneRequest request{setup_.room,
                             setup_.air,
                             setup_.head,
                             setup_.sample_rate,
                             setup_.listener,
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
};
} // namespace grms
