// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A session of the studio, on the message thread: the room and its instruments, the listener, and what plays them on
// the audio thread (session/audio_graph.hpp). Opening it takes a second or two, off the message thread: the head
// read, the room designed, the machine measured (scene/cost_probe.hpp), each instrument solved, then the scene
// designed within the share of each block left to it. Each player of the setup plays the instruments that name them
// (session/players/stand_performer.hpp), knowing where each stands; what each kind brings, its voice, its points, its
// parts, where its player aims on it and who plays it, is asked of the kind (session/kinds/session_kinds.hpp). Moving
// the listener or an instrument asks the scene solver again, tells the players where the instruments went and designs
// again the sympathy of the instruments through the room's air (session/sympathy/air_sympathy.hpp); the audio thread
// takes them at its next block. Each instrument plays its parts as the conductor's sections say
// (session/conductor/song_compiler.hpp), the piece or one section looped while it is composed (models/listening.hpp),
// along the song's clock (session/transport.hpp). The audio thread is stopped before the session is destroyed.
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
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "constants/catalogue.hpp"
#include "constants/handpan/sound.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/handpan/part_rehearsal.hpp"
#include "kit/realtime_workers.hpp"
#include "kit/vector_math.hpp"
#include "modules/instruments/instrument_bodies.hpp"
#include "modules/players/stand_planner.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "models/compiled_part.hpp"
#include "models/composition.hpp"
#include "models/conductor.hpp"
#include "models/hand.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/handpan/hand_pan_body.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/rehearsed_pan.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/hrir_set.hpp"
#include "models/instrument_placement.hpp"
#include "models/listening.hpp"
#include "models/part_schedule.hpp"
#include "models/machine_costs.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/resonance.hpp"
#include "models/touch_target.hpp"
#include "models/gesture.hpp"
#include "models/ghost_note.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/scene_request.hpp"
#include "models/scene_time.hpp"
#include "models/admission.hpp"
#include "models/stand_entry.hpp"
#include "models/stand_limbs.hpp"
#include "models/stand_plan.hpp"
#include "models/studio_setup.hpp"
#include "scene/cost_probe.hpp"
#include "scene/instrument_points.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/scene_designer.hpp"
#include "scene/scene_solver.hpp"
#include "scene/time_budget.hpp"
#include "session/audio_graph.hpp"
#include "session/composition_history.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/kinds/hand_pan_session.hpp"
#include "session/kinds/session_kinds.hpp"
#include "session/conductor/song_compiler.hpp"
#include "session/parts/ghost_choices.hpp"
#include "session/parts/ghost_notes.hpp"
#include "session/parts/part_list_editor.hpp"
#include "session/players/handpan_targets.hpp"
#include "session/players/stand_editor.hpp"
#include "session/players/stand_performer.hpp"
#include "session/room/room_editor.hpp"
#include "session/sympathy/air_sympathy.hpp"

namespace grms
{
class StudioSession
{
public:
    // the heads under `heads` (HeadFiles); `on_helper_start` runs first on each helper thread (its priority)
    StudioSession(const std::filesystem::path& heads, StudioSetup setup, std::function<void()> on_helper_start = {})
        : setup_(std::move(setup)), head_(read_head(heads, setup_)),
          designer_(head_, setup_.project.room, setup_.project.air, setup_.sample_rate),
          workers_(setup_.threads > 1 ? setup_.threads - 1 : 0, 0.0, std::move(on_helper_start)),
          scene_solver_(HeadFiles(heads)),
          scene_worker_(scene_solver_)
    {
        for (const PlacedInstrument& placed : setup_.project.instruments)
            if (placed.player >= setup_.project.players.size())
                throw std::invalid_argument("an instrument of the session is played by no player of it");
        if (!setup_.costs || setup_.costs->sample_rate != setup_.sample_rate || setup_.costs->block != setup_.block ||
            setup_.costs->threads != setup_.threads)
            setup_.costs = CostProbe::measure(designer_, setup_.block, setup_.threads);
        const TimeBudget time(SceneTime{costs(), setup_.scene_share});
        capacity_ = time.most_sources();
        graph_.prepare(designer_, capacity_, capacity_, scene_worker_, std::min(setup_.path_budget, time.most_paths()),
                       setup_.block, &workers_);
        place_taken_.assign(capacity_, false);
        source_taken_.assign(capacity_, false);
        const std::size_t instruments = setup_.project.instruments.size();
        voices_.resize(instruments);
        rooms_.resize(instruments);
        left_out_.assign(instruments, false);
        if (!load_missing()) // those beyond what the machine hears kept in the project, not played
            throw std::runtime_error("an instrument of the session could not be solved");
        restage();
        graph_.transport().set_tempo(setup_.project.tempo);
    }

    StudioSession(const StudioSession&) = delete;
    StudioSession& operator=(const StudioSession&) = delete;

    // what the sound card's callback runs (on the audio thread)
    AudioGraph& graph() { return graph_; }

    const StudioSetup& setup() const { return setup_; }
    const MachineCosts& costs() const { return *setup_.costs; }

    // a gesture for the next block, from one thread per producer (session/audio_graph.hpp), for an instrument of the
    // project (or any of a player's); one for an instrument the machine does not play is dropped (false)
    bool play(const Gesture& event, std::size_t producer = 0)
    {
        Gesture played = event;
        if (event.instrument != ANY_INSTRUMENT)
        {
            if (event.instrument >= rooms_.size() || !rooms_[event.instrument].roster)
                return false;
            played.instrument = *rooms_[event.instrument].roster;
        }
        return graph_.play(played, producer);
    }

    // the points the machine hears at most (scene/time_budget.hpp): every instrument's together
    std::size_t capacity() const { return capacity_; }

    // whether instrument `instrument` is played (the machine heard it when it was loaded)
    bool loaded(std::size_t instrument) const { return instrument < voices_.size() && voices_[instrument]; }
    // the points an instrument of `body` radiates from, as many sources of the room as it takes
    static std::size_t points_of(const InstrumentBody& body) { return SessionKinds::points(body); }

    // whether instrument `instrument` was left out by the one using the studio (choose_loaded): never loaded again by
    // itself, whatever room the machine has
    bool left_out(std::size_t instrument) const { return instrument < left_out_.size() && left_out_[instrument]; }

    // the share of the scene's time `points` radiating points take, each heard along its direct path (above 1: more
    // than the machine hears, scene/time_budget.hpp)
    double load(std::size_t points) const { return TimeBudget(SceneTime{costs(), setup_.scene_share}).load(points); }

    // the instruments played, chosen: `wanted` says for each instrument of the project whether it is (those beyond
    // what the machine hears left unplayed, in order); the others left out until chosen again
    void choose_loaded(const std::vector<bool>& wanted)
    {
        for (std::size_t i = 0; i < voices_.size(); ++i)
        {
            left_out_[i] = i >= wanted.size() || !wanted[i];
            if (left_out_[i] && voices_[i])
                unload(i);
        }
        load_missing();
        restage();
    }

    // the loudest instrument `instrument` radiated since it was last asked (full scale at 1 m; 0 when not played)
    float radiated(std::size_t instrument)
    {
        return loaded(instrument) ? graph_.radiated(rooms_[instrument].place) : 0.0f;
    }

    // what the audio thread no longer uses, freed (the players and instruments a roster left behind)
    void collect()
    {
        const std::uint64_t taken = graph_.roster_taken();
        std::erase_if(retired_, [taken](const Retired& r) { return r.roster <= taken; });
    }

    // the gestures `player` could not play since it was last asked (two hands have their limits)
    std::uint64_t refused(std::size_t player)
    {
        return player < performers_.size() ? performers_[player]->refused() : 0;
    }

    std::size_t player_count() const { return performers_.size(); }

    // one thread but the audio one: the oldest touch `player`'s hands played (or that they refused) not yet read
    std::optional<PlayedTouch> played(std::size_t player)
    {
        return player < performers_.size() ? performers_[player]->played() : std::nullopt;
    }

    // who `player` is, from the next block on
    void set_player(std::size_t player, const PlayerHands& hands)
    {
        setup_.project.players.at(player).hands = hands;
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

    // what is composed: the conductor, and who plays (the players, each instrument as it stands, with its parts)
    Composition composition() const
    {
        Composition composition{setup_.project.conductor};
        composition.players = setup_.project.players;
        composition.instruments = setup_.project.instruments;
        composition.room = setup_.project.room;
        composition.room_name = setup_.project.room_name;
        composition.origin = origin_;
        return composition;
    }

    // what is composed, all of it at once, played from the next block on
    void set_composition(const Composition& composition)
    {
        const Composition before = this->composition();
        compose(composition);
        history_.changed(before, composition);
    }

    // the parts composed for instrument `instrument` (parts of its kind: none else changes), the piece played with them
    // from the next block on
    void set_parts(std::size_t instrument, const std::vector<handpan::HandPanPart>& parts)
    {
        assign_parts(instrument, parts);
    }
    void set_parts(std::size_t instrument, const std::vector<didgeridoo::DidgeridooPart>& parts)
    {
        assign_parts(instrument, parts);
    }

    // every change to what is composed is a step that can be undone, a gesture between these one step however many
    // changes it makes (session/composition_history.hpp)
    void begin_gesture() { history_.begin_gesture(composition()); }
    void end_gesture() { history_.end_gesture(composition()); }
    // a draft (session/composition_history.hpp): kept as one step, or dropped and what it changed brought back, the
    // listener where it was too
    void begin_draft()
    {
        if (!history_.in_draft())
            draft_listener_ = setup_.project.listener;
        history_.begin_draft(composition());
    }
    void keep_draft() { history_.keep_draft(composition()); }
    bool drop_draft()
    {
        Composition before = composition();
        if (!history_.drop_draft(before))
            return false;
        compose(before);
        move_listener(draft_listener_);
        return true;
    }
    bool can_undo() const { return history_.can_undo(); }
    bool can_redo() const { return history_.can_redo(); }

    // whether `player` can take one more `kind` radiating from `points` points: their body
    // (modules/players/stand_planner.hpp), then the room (the points the machine hears)
    Admission admit(std::size_t player, const InstrumentKind& kind, std::size_t points) const
    {
        const Admission body = StandEditor::admit(composition(), player, kind);
        if (!body.admitted())
            return body;
        const bool place = std::ranges::find(place_taken_, false) != place_taken_.end();
        const auto sources = static_cast<std::size_t>(std::ranges::count(source_taken_, false));
        if (!place || sources < points)
            return {Admission::Refused::room, 0};
        return {};
    }

    // who plays, changed (session/players/stand_editor.hpp), each change a step of the history: a hand pan of `notes`
    // added to `player`'s stand (its index, none when refused: admit() says why); `notes` taken by value, as they may
    // be another hand pan's, which the change moves
    std::optional<std::size_t> add_hand_pan(std::size_t player, std::vector<int> notes)
    {
        handpan::HandPanBody pan;
        pan.settings.notes = std::move(notes);
        return add_instrument(player, std::move(pan));
    }

    // an instrument of any kind added to `player`'s stand, as above; a didgeridoo's bore held first within what was
    // measured (instruments/didgeridoo/bore_designer.hpp), so that it stands as long as it sounds
    std::optional<std::size_t> add_instrument(std::size_t player, InstrumentBody body)
    {
        if (auto* didgeridoo = std::get_if<didgeridoo::DidgeridooBody>(&body))
            didgeridoo->design = didgeridoo::BoreDesigner::held(didgeridoo->design);
        if (!admit(player, InstrumentBodies::kind(body), points_of(body)).admitted())
            return std::nullopt;
        return edit_stand([&](Composition& c) { return StandEditor::add(c, player, std::move(body)); });
    }

    // didgeridoo `instrument`'s bore, wall and tree (its design held: instruments/didgeridoo/bore_holder.hpp), one
    // step of the history; its voice solves the new bore on its worker
    bool set_bore(std::size_t instrument, const didgeridoo::BoreDesign& design, didgeridoo::BoreWall wall,
                  std::uint64_t tree)
    {
        return edit_stand([&](Composition& c) { return StandEditor::set_bore(c, instrument, design, wall, tree); });
    }

    void remove_instrument(std::size_t instrument)
    {
        edit_stand([&](Composition& c) {
            StandEditor::remove(c, instrument);
            return true;
        });
    }

    bool give_instrument(std::size_t instrument, std::size_t player)
    {
        return edit_stand([&](Composition& c) { return StandEditor::give(c, instrument, player); });
    }

    std::size_t add_player()
    {
        return edit_stand([&](Composition& c) { return StandEditor::add_player(c, setup_.project.room.size); });
    }

    bool remove_player(std::size_t player)
    {
        return edit_stand([&](Composition& c) { return StandEditor::remove_player(c, player); });
    }

    void move_player(std::size_t player, const Pose& place)
    {
        edit_stand([&](Composition& c) {
            StandEditor::move_player(c, player, place);
            return true;
        });
    }

    // hand pan `instrument`, on a stand, raised or lowered to `height` (m); whether it was
    // (session/players/stand_editor.hpp)
    bool set_height(std::size_t instrument, double height)
    {
        return edit_stand([&](Composition& c) { return StandEditor::set_height(c, instrument, height); });
    }

    // the instruments of `player`'s stand standing on stands raised together by `rise` (m), as near to it as each
    // allows (session/players/stand_editor.hpp); the rise made
    double raise_stand(std::size_t player, double rise)
    {
        return edit_stand([&](Composition& c) { return StandEditor::raise_stand(c, player, rise); });
    }

    void set_posture(std::size_t player, Posture posture)
    {
        edit_stand([&](Composition& c) {
            StandEditor::set_posture(c, player, posture);
            return true;
        });
    }

    // hand pan `instrument` tuned to `notes` (its ding first; as many as its fields), solved again
    void set_notes(std::size_t instrument, const std::vector<int>& notes)
    {
        edit_stand([&](Composition& c) {
            handpan::HandPanBody* pan =
                instrument < c.instruments.size() ? std::get_if<handpan::HandPanBody>(&c.instruments[instrument].body)
                                                  : nullptr;
            if (pan != nullptr && notes.size() == pan->settings.notes.size())
                pan->settings.notes = notes;
            return true;
        });
    }

    void rename_player(std::size_t player, const std::string& name)
    {
        edit_stand([&](Composition& c) {
            StandEditor::rename_player(c, player, name);
            return true;
        });
    }

    void rename_instrument(std::size_t instrument, const std::string& name)
    {
        edit_stand([&](Composition& c) {
            StandEditor::rename(c, instrument, name);
            return true;
        });
    }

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

    // where instrument `instrument` is in its part `part` at the beat `beat` of the song's clock, -1 when it does not
    // play that part then
    double part_beat(std::size_t instrument, int part, double beat) const
    {
        const InstrumentBody& body = setup_.project.instruments.at(instrument).body;
        if (part < 0 || part >= PartListEditor::count(body) || !heard(instrument))
            return -1.0;
        const double length = PartListEditor::beats(body, part);
        const Conductor played = played_conductor();
        const std::vector<SectionSpan> spans = SongCompiler::spans(played);
        return SongCompiler::part_beat(played, spans, SongCompiler::song_place(played, spans, beat), instrument, part,
                                       length);
    }

    // which hand plays each hit of hand pan `instrument`'s part `part`, as its player plays it where it stands, at the
    // tempo (instruments/handpan/part_rehearsal.hpp): in the section and variant listened to when they play the part,
    // else in the first that play it, its player's other hand pans playing what they play there (when heard); alone
    // and looped when no section plays it. None for a hit refused; all none before the models; nothing for an
    // instrument that is not a hand pan
    std::vector<std::optional<Hand>> rehearse(std::size_t instrument, int part) const
    {
        const PlacedInstrument& pan = setup_.project.instruments.at(instrument);
        const handpan::HandPanBody* body = hand_pan_body(instrument);
        if (body == nullptr || part < 0 || part >= static_cast<int>(body->parts.size()))
            return {};
        const handpan::Pattern& pattern = body->parts[static_cast<std::size_t>(part)].pattern;
        const PlayerHands& player = setup_.project.players.at(pan.player).hands;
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
                                                 HandpanTargets::of(model->sound(), pan.pose), limbs_of(instrument),
                                                 setup_.project.tempo);

        const std::vector<CompiledPart> songs = // the section once, in the variant that plays the part
            SongCompiler::section_once(setup_.project.conductor, section, variant, compiled_parts());
        std::vector<std::shared_ptr<const handpan::HandpanModel>> models; // alive through the rehearsal
        std::vector<handpan::RehearsedPan> pans;
        std::size_t told = 0;
        for (std::size_t i = 0; i < setup_.project.instruments.size(); ++i)
        {
            if (setup_.project.instruments[i].player != pan.player || (i != instrument && !heard(i)) ||
                hand_pan_body(i) == nullptr) // the other kinds leave the hands to the hand pans
                continue;
            models.push_back(hand_pan(i));
            if (models.back() == nullptr)
                return std::vector<std::optional<Hand>>(pattern.hits.size());
            if (i == instrument)
                told = pans.size();
            pans.push_back({&models.back()->sound(),
                            HandpanTargets::of(models.back()->sound(), setup_.project.instruments[i].pose), songs[i],
                            limbs_of(i)});
        }
        return handpan::PartRehearsal::hands(pans, told, pattern.hits.size(), player, setup_.project.tempo);
    }

    // whether the roll of `composed` shows `other` (session/parts/ghost_choices.hpp), and the composer's choice of it:
    // how it is shown, no step of the history, nothing heard changes
    bool ghost_shown(std::size_t composed, std::size_t other) const
    {
        return GhostChoices::shown(setup_.project.players, setup_.project.instruments, composed, other);
    }
    void show_ghost(std::size_t composed, std::size_t other, bool shown)
    {
        GhostChoices::set(setup_.project.instruments, composed, other, shown);
    }

    // what every instrument plays in section `section`'s variant `variant`, as the roll shows it under a part
    // composed there (session/parts/ghost_notes.hpp), by instrument then beat
    std::vector<GhostNote> ghost_notes(int section, int variant) const
    {
        const std::vector<CompiledPart> songs =
            SongCompiler::section_once(setup_.project.conductor, section, variant, compiled_parts());
        std::vector<GhostNote> notes;
        for (std::size_t i = 0; i < songs.size(); ++i)
        {
            const PlacedInstrument& placed = setup_.project.instruments[i];
            const std::vector<GhostNote> played =
                GhostNotes::of(songs[i], i, placed.player, InstrumentBodies::kind(placed.body).pitched);
            notes.insert(notes.end(), played.begin(), played.end());
        }
        return notes;
    }

    // every instrument playing what the session listens to (the piece or a section looped; the instrument alone
    // heard): its gestures to the graph, where its parts play to its player (for those read along the clock)
    void play_piece()
    {
        const Conductor played = played_conductor();
        std::vector<CompiledPart> songs = SongCompiler::compile(played, compiled_parts());
        std::vector<int> counts;
        for (const PlacedInstrument& placed : setup_.project.instruments)
            counts.push_back(PartListEditor::count(placed.body));
        std::vector<PartSchedule> schedules = SongCompiler::schedules(played, counts);
        std::vector<std::size_t> held(setup_.project.players.size(), 0); // each player's instruments played so far
        for (std::size_t i = 0; i < songs.size(); ++i)
        {
            if (!heard(i))
            {
                songs[i].gestures.clear();
                schedules[i].parts.clear();
            }
            if (!loaded(i))
                continue;
            const PlacedInstrument& placed = setup_.project.instruments[i];
            graph_.set_part(rooms_[i].place, songs[i]);
            if (placed.player < performers_.size())
                performers_[placed.player]->set_song(held[placed.player]++, placed.body, schedules[i]);
        }
    }

    // the song's clock: played, paused and stopped from any thread
    Transport& transport() { return graph_.transport(); }

    // what the piece plays now, as the clock is shown (the conductor as it is played)
    NowPlaying now_playing()
    {
        return SongCompiler::now(played_conductor(), transport().shown_beat(), transport().shown_playing());
    }

    // the piece's tempo (BPM), from the next block on
    void set_tempo(double bpm)
    {
        graph_.transport().set_tempo(bpm);
        setup_.project.tempo = graph_.transport().tempo();
    }

    // the room built (session/room/room_editor.hpp), each change a step of the history, heard once the scene solver has
    // designed it again: its size (held; the players and the listener kept inside), a face's material, a finish, its
    // name, or all of them from a place offered (constants/places.hpp); a wall or the ceiling moved, what is inside
    // left where it stands in the place (the listener too)
    void resize_room(const Vector3& size)
    {
        edit_stand([&](Composition& c) { RoomEditor::resize(c, size); });
    }
    void move_room_face(RoomFace face, double by)
    {
        edit_stand([&](Composition& c) { RoomEditor::move_face(c, face, by); });
    }
    void set_room_face(RoomFace face, SurfaceMaterialId material)
    {
        edit_stand([&](Composition& c) { RoomEditor::set_face(c, face, material); });
    }
    void finish_room(RoomFinish finish)
    {
        edit_stand([&](Composition& c) { RoomEditor::finish(c, finish); });
    }
    void rename_room(const std::string& name)
    {
        edit_stand([&](Composition& c) { c.room_name = name; });
    }
    void start_from(const PlacePreset& place)
    {
        edit_stand([&](Composition& c) { RoomEditor::start_from(c, place); });
    }

    void move_listener(const Pose& listener)
    {
        setup_.project.listener = listener;
        request_scene();
    }

    // each instrument played where it stands, with the points it radiates from in its own axes (in the project's
    // order)
    std::vector<InstrumentPlacement> instruments() const
    {
        std::vector<InstrumentPlacement> placed;
        for (std::size_t i = 0; i < voices_.size(); ++i)
            if (loaded(i))
                placed.push_back({setup_.project.instruments[i].pose, voices_[i]->points()});
        return placed;
    }

    // the hand pan `instrument` as last solved (null before the first, when not played, or not a hand pan), to draw it
    std::shared_ptr<const handpan::HandpanModel> hand_pan(std::size_t instrument) const
    {
        return loaded(instrument) && hand_pan_body(instrument) != nullptr
                   ? HandPanSession::of(*voices_[instrument]).model()
                   : nullptr;
    }

    // what instrument `instrument` is when it is a hand pan (null when it is not, or not there): what the hand pan's
    // widgets draw and change
    const handpan::HandPanBody* hand_pan_body(std::size_t instrument) const
    {
        return instrument < setup_.project.instruments.size()
                   ? std::get_if<handpan::HandPanBody>(&setup_.project.instruments[instrument].body)
                   : nullptr;
    }

    // the last scene designed (null before the first), to draw it
    std::shared_ptr<const SceneDesign> scene() const { return scene_worker_.shown_model(); }

    // blocks until the scene asked for is designed (tests, offline renders)
    void wait_idle() const { scene_worker_.wait_idle(); }

    // why the last scene asked for could not be designed (empty after a success)
    std::optional<std::string> scene_error() const { return scene_worker_.last_error(); }

    // which limbs of `player` meet each demand of each instrument of their stand (in the project's order), or which one
    // their body cannot play (modules/players/stand_planner.hpp)
    StandPlan stand(std::size_t player) const
    {
        std::vector<StandEntry> entries;
        for (const PlacedInstrument& placed : setup_.project.instruments)
            if (placed.player == player)
                entries.push_back({&InstrumentBodies::kind(placed.body), InstrumentBodies::supported(placed.body)});
        return StandPlanner::plan(entries, setup_.project.players.at(player).hands.handedness);
    }

    // the limbs each of `player`'s instruments is played with: their stand's (none for one it cannot play)
    StandLimbs stand_limbs(std::size_t player) const
    {
        const StandPlan plan = stand(player);
        StandLimbs limbs;
        std::size_t place = 0; // in the stand
        for (std::size_t i = 0; i < setup_.project.instruments.size(); ++i)
            if (setup_.project.instruments[i].player == player)
            {
                if (loaded(i))
                    limbs.instruments.push_back(plan.of(place));
                ++place;
            }
        return limbs;
    }

private:
    // where an instrument of the project plays in the graph: its place, the scene's source of each of its points, its
    // number in the roster (none: not played)
    struct Room
    {
        bool held = false; // a place and sources taken for it
        std::size_t place = 0;
        std::vector<std::size_t> sources;
        std::optional<std::size_t> roster = std::nullopt;
    };

    // what a roster left behind, freed once the audio thread has taken a roster at least as new
    struct Retired
    {
        std::uint64_t roster = 0;
        std::unique_ptr<StandPerformer> performer;
        std::unique_ptr<InstrumentVoice> voice;
    };

    template <class Part>
    void assign_parts(std::size_t instrument, const std::vector<Part>& parts)
    {
        const Composition before = composition();
        std::visit(
            [&parts](auto& body) {
                if constexpr (std::is_same_v<decltype(body.parts), std::vector<Part>>)
                    body.parts = parts;
            },
            setup_.project.instruments.at(instrument).body);
        play_piece();
        history_.changed(before, composition());
    }

    // the limbs instrument `instrument` is played with, by its player's stand
    LimbSet limbs_of(std::size_t instrument) const
    {
        const std::size_t player = setup_.project.instruments.at(instrument).player;
        std::size_t place = 0; // its place in its player's stand
        for (std::size_t i = 0; i < instrument; ++i)
            place += setup_.project.instruments[i].player == player ? 1 : 0;
        return stand(player).of(place);
    }

    // what is composed set, played from the next block on
    void compose(const Composition& composition)
    {
        setup_.project.room_name = composition.room_name;
        const bool rebuilt = !(composition.room == setup_.project.room);
        if (rebuilt) // the room first: the players stand in it, the scene is designed in it
        {
            // the listener where they stood in the place: moved as the axes' origin moved under them, kept inside
            Pose listener = setup_.project.listener;
            listener.position = VectorMath::add(listener.position, VectorMath::subtract(origin_, composition.origin));
            setup_.project.room = composition.room;
            setup_.project.listener = RoomEditor::inside(listener, composition.room.size);
        }
        origin_ = composition.origin;
        if (!composition.players.empty())
        {
            const Composition now = this->composition();
            const bool same = StandEditor::same_stand(now, composition);
            if (!same && StandEditor::only_moved(now, composition))
                relocate(composition);
            else if (!same)
                restand(composition);
        }
        setup_.project.conductor = composition.conductor;
        for (std::size_t i = 0; i < setup_.project.instruments.size() && i < composition.instruments.size(); ++i)
            setup_.project.instruments[i].body = composition.instruments[i].body; // its parts: the rest is the same
        if (rebuilt)
            request_scene();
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

    // each instrument's parts compiled once, as the song compiler lays them (session/kinds/session_kinds.hpp)
    std::vector<std::vector<CompiledPart>> compiled_parts() const
    {
        std::vector<std::vector<CompiledPart>> parts;
        for (std::size_t i = 0; i < setup_.project.instruments.size(); ++i)
            parts.push_back(SessionKinds::compile(setup_.project.instruments[i].body, i));
        return parts;
    }

    // whether instrument `instrument` is heard: no instrument alone, or this one
    bool heard(std::size_t instrument) const
    {
        const int solo = listening_.solo;
        return solo < 0 || solo >= static_cast<int>(setup_.project.instruments.size()) ||
               static_cast<std::size_t>(solo) == instrument;
    }

    static HrirSet read_head(const std::filesystem::path& heads, const StudioSetup& setup)
    {
        const std::optional<std::filesystem::path> file = HeadFiles(heads).at(setup.project.head, setup.sample_rate);
        if (!file)
            throw std::invalid_argument("the head is not measured at this sample rate");
        return SofaReader::load(*file);
    }

    // where `player` aims on each of their instruments played, told to them
    void tell_reach(std::size_t player)
    {
        PlayerReach reach;
        for (std::size_t i = 0; i < setup_.project.instruments.size(); ++i)
            if (setup_.project.instruments[i].player == player && loaded(i))
            {
                const PlacedInstrument& placed = setup_.project.instruments[i];
                reach.instruments.push_back(SessionKinds::targets(placed.body, *voices_[i], placed.pose));
            }
        performers_.at(player)->set_reach(reach);
    }

    // the modes the room's air couples between the instruments as they stand now, told to the audio thread
    void design_sympathy()
    {
        std::vector<std::vector<Resonance>> modes; // the instruments played, as the graph numbers them
        for (const std::unique_ptr<InstrumentVoice>& voice : voices_)
            if (voice)
                modes.push_back(voice->resonances());
        const std::vector<InstrumentPlacement> placed = instruments();
        graph_.set_sympathy(
            AirSympathy::design(placed, modes, AirDensity::of(setup_.project.air), SoundSpeed::of(setup_.project.air),
                                static_cast<double>(setup_.block) / setup_.sample_rate));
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
                             SceneTime{costs(), setup_.scene_share}};
        for (std::size_t i = 0; i < voices_.size(); ++i)
            if (loaded(i))
                for (std::size_t p = 0; p < voices_[i]->points().size(); ++p)
                    request.places.push_back(rooms_[i].sources[p]);
        request.roster = graph_.posted();
        scene_worker_.request(request);
    }

    // a change of who plays, or of the room, made on what is composed, a step of the history: what `edit` returns
    template <class Edit>
    std::invoke_result_t<Edit&, Composition&> edit_stand(Edit edit)
    {
        Composition c = composition();
        if constexpr (std::is_void_v<std::invoke_result_t<Edit&, Composition&>>)
        {
            edit(c);
            set_composition(c);
        }
        else
        {
            auto result = edit(c);
            set_composition(c);
            return result;
        }
    }

    // who plays as `c` says (its players, its instruments and their parts): each instrument keeps the voice and the
    // room it had (the one of the same build, name and pose first; then the one of the same kind, name and pose,
    // rebuilt: its room kept, its voice solved again; then the one of the same build), a new one solved in a room free
    // if the machine has one; the rest left once the audio thread has taken the roster without them
    void restand(const Composition& c)
    {
        std::vector<PlacedInstrument> pans = c.instruments;
        for (const PlacedInstrument& pan : pans)
            if (pan.player >= c.players.size())
                throw std::invalid_argument("an instrument of the session is played by no player of it");
        const std::vector<PlacedInstrument>& before = setup_.project.instruments;
        std::vector<std::optional<std::size_t>> was(pans.size()); // the instrument of before each one is
        std::vector<bool> matched(before.size(), false), retuned(pans.size(), false);
        const auto keep = [&](const auto& same) {
            for (std::size_t i = 0; i < pans.size(); ++i)
                for (std::size_t j = 0; j < before.size() && !was[i]; ++j)
                    if (!matched[j] && same(before[j], pans[i]))
                    {
                        was[i] = j;
                        matched[j] = true;
                    }
        };
        keep([](const PlacedInstrument& a, const PlacedInstrument& b) {
            return InstrumentBodies::same_build(a.body, b.body) && a.name == b.name && a.pose == b.pose;
        });
        for (std::size_t i = 0; i < pans.size(); ++i)
            retuned[i] = !was[i];
        keep([](const PlacedInstrument& a, const PlacedInstrument& b) {
            return a.body.index() == b.body.index() && a.name == b.name && a.pose == b.pose;
        });
        for (std::size_t i = 0; i < pans.size(); ++i)
            retuned[i] = retuned[i] && was[i].has_value();
        keep([](const PlacedInstrument& a, const PlacedInstrument& b) {
            return InstrumentBodies::same_build(a.body, b.body);
        });
        for (std::size_t j = 0; j < before.size(); ++j)
            if (!matched[j] && voices_[j]) // no instrument of `c` plays as it did: its room free, its voice left
                unload(j);
        std::vector<std::unique_ptr<InstrumentVoice>> voices(pans.size());
        std::vector<Room> rooms(pans.size());
        std::vector<bool> left_out(pans.size(), false);
        for (std::size_t i = 0; i < pans.size(); ++i)
            if (was[i])
            {
                const std::size_t j = *was[i];
                if (retuned[i] && voices_[j]) // its room kept for the voice solved again
                    retired_.push_back({graph_.posted() + 1, nullptr, std::move(voices_[j])});
                voices[i] = std::move(voices_[j]);
                rooms[i] = rooms_[j];
                left_out[i] = left_out_[j];
            }
        voices_ = std::move(voices);
        rooms_ = std::move(rooms);
        left_out_ = std::move(left_out);
        setup_.project.players = c.players;
        setup_.project.instruments = std::move(pans);
        load_missing();
        if (listening_.solo >= static_cast<int>(voices_.size()))
            listening_.solo = -1;
        restage();
    }

    // the players and their instruments of `c` standing where it says, nothing else changed: no one left or restaged
    // (what their hands hold goes on), where each one reaches told, the room's air and the scene designed again
    void relocate(const Composition& c)
    {
        setup_.project.players = c.players;
        for (std::size_t i = 0; i < c.instruments.size(); ++i)
            setup_.project.instruments[i].pose = c.instruments[i].pose;
        for (std::size_t p = 0; p < performers_.size(); ++p)
            tell_reach(p);
        design_sympathy();
        request_scene();
    }

    // instrument `instrument` no longer played: its room free, its voice left once the audio thread has taken the
    // next roster
    void unload(std::size_t instrument)
    {
        free_room(rooms_[instrument]);
        retired_.push_back({graph_.posted() + 1, nullptr, std::move(voices_[instrument])});
    }

    // each instrument not played nor left out, solved in a room free if the machine has one, before it is staged: its
    // points, its modes and where its player aims on it are what the scene, the sympathy and its player's reach are
    // made of; whether each one solved (one that did not is left unplayed)
    bool load_missing()
    {
        std::vector<std::size_t> loading;
        for (std::size_t i = 0; i < voices_.size(); ++i)
            if (!voices_[i] && !left_out_[i] && (rooms_[i].held || take_room(i)))
            {
                voices_[i] =
                    SessionKinds::voice(setup_.project.instruments[i].body, setup_.project.air, setup_.sample_rate);
                loading.push_back(i);
            }
        bool solved = true;
        for (const std::size_t i : loading)
        {
            voices_[i]->wait_idle();
            if (!voices_[i]->solved())
            {
                free_room(rooms_[i]);
                voices_[i].reset();
                solved = false;
            }
        }
        return solved;
    }

    void free_room(Room& room)
    {
        if (!room.held)
            return;
        room.held = false;
        place_taken_[room.place] = false;
        for (const std::size_t source : room.sources)
            source_taken_[source] = false;
    }

    // where instrument `instrument` plays in the graph: a place and a source for each of its points, if the machine
    // has them free
    bool take_room(std::size_t instrument)
    {
        const std::size_t points = points_of(setup_.project.instruments[instrument].body);
        const auto place = std::ranges::find(place_taken_, false);
        const auto free = static_cast<std::size_t>(std::ranges::count(source_taken_, false));
        if (place == place_taken_.end() || free < points)
            return false;
        Room& room = rooms_[instrument];
        room.held = true;
        room.place = static_cast<std::size_t>(place - place_taken_.begin());
        *place = true;
        room.sources.clear();
        for (std::size_t s = 0; s < source_taken_.size() && room.sources.size() < points; ++s)
            if (!source_taken_[s])
            {
                source_taken_[s] = true;
                room.sources.push_back(s);
            }
        return true;
    }

    // the instruments and players the graph plays from now on, as the project and what is loaded say; the players
    // it played before kept until the audio thread leaves them
    void restage()
    {
        std::vector<std::unique_ptr<StandPerformer>> performers;
        GraphRoster roster;
        for (std::size_t p = 0; p < setup_.project.players.size(); ++p)
        {
            std::vector<std::size_t> played;
            std::vector<const InstrumentBody*> bodies;
            std::vector<InstrumentVoice*> voices;
            for (std::size_t i = 0; i < setup_.project.instruments.size(); ++i)
                if (setup_.project.instruments[i].player == p && loaded(i))
                {
                    played.push_back(i);
                    bodies.push_back(&setup_.project.instruments[i].body);
                    voices.push_back(voices_[i].get());
                }
            performers.push_back(SessionKinds::performer(played, bodies, voices, setup_.project.players[p].hands));
            roster.players.push_back(performers.back().get());
        }
        std::vector<std::size_t> held(setup_.project.players.size(), 0); // each player's instruments so far
        for (std::size_t i = 0; i < voices_.size(); ++i)
        {
            rooms_[i].roster.reset();
            if (!loaded(i))
                continue;
            const std::size_t player = setup_.project.instruments[i].player;
            rooms_[i].roster = roster.instruments.size();
            GraphRoster::Instrument instrument;
            instrument.voice = voices_[i].get();
            instrument.place = rooms_[i].place;
            instrument.sources = rooms_[i].sources;
            instrument.player = player;
            instrument.index = held[player]++;
            roster.instruments.push_back(std::move(instrument));
            roster.voices.push_back(voices_[i].get());
        }
        graph_.set_roster(std::move(roster));
        for (std::unique_ptr<StandPerformer>& old : performers_)
            retired_.push_back({graph_.posted(), std::move(old), nullptr});
        performers_ = std::move(performers);
        for (std::size_t p = 0; p < performers_.size(); ++p)
        {
            tell_reach(p);
            performers_[p]->set_limbs(stand_limbs(p));
        }
        design_sympathy();
        request_scene();
        play_piece();
        collect();
    }

    StudioSetup setup_;
    HrirSet head_;
    SceneDesigner designer_; // holds head_
    RealtimeWorkers workers_;
    std::vector<std::unique_ptr<InstrumentVoice>> voices_;     // by instrument of the project (null: not played)
    std::vector<std::unique_ptr<StandPerformer>> performers_; // by player
    std::vector<Room> rooms_;                                 // by instrument of the project
    std::vector<bool> left_out_;                              // by instrument of the project
    std::size_t capacity_ = 0;
    std::vector<bool> place_taken_, source_taken_;
    std::vector<Retired> retired_;
    SceneSolver scene_solver_;
    AudioGraph::SceneWorker scene_worker_;
    AudioGraph graph_;
    Listening listening_;
    CompositionHistory history_;
    Vector3 origin_{}; // where the room's axes start in the place (models/composition.hpp)
    Pose draft_listener_{}; // where the listener was when the draft began
};
} // namespace grms
