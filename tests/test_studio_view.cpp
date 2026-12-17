// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Composing on a card (Anthony, 16/12/2026), in the studio's view (app/studio_view.hpp) on the first session opened
// without a sound card at 48 kHz, blocks of 128: a piece of three cards (the intro and the outro play a groove, the
// verse rests) playing. A double click on the verse's row makes a new part there and dives into it: the verse looped
// with all its instruments, its card outlined and its row tinted, the conductor itself unchanged; a hit drawn is in the
// card at once; leaving, the clock is at the verse's start in the piece, still playing, the part heard there (before,
// the clock ran on while a part played alone and the piece was over when it was left). While composing, a click on
// another card composes the part there; a card's part chosen in place is the roll's; the card composed removed, the
// roll is left. A card's bars, signature and repeats are chosen in place. The hand pan double-clicked in the room
// composes the card playing. A card's variant made (a copy of its parts), composed alone, played by a repeat chosen on
// the card, removed. The conductor made taller or shorter by the bar between it and the room, within bounds, and the
// players by theirs; a card's removal asked first. A double click in the head's dial brings the listener home; the
// space bar stops the piece and plays it again; an instrument Shift-dragged turns its player and their stand, one
// Ctrl-dragged up is raised on its stand (grabbed by its dome, seen from the side), with Alt too its whole stand;
// each gesture's guides shown while it lasts. The master card shows each repeat in the piece's order, a click on it
// places the playhead, and the card playing rings the letter of its repeat; a card folded narrows, no step undone.
// Over each instrument in the room, what it plays (its card and part while the piece plays, its scale stopped); the
// instrument picked the same everywhere, picked on a card's row or in the room. Beside the roll, its navigator: a box
// shows the other's notes under the part or hides them, a card is composed, another instrument too (and picked). The
// room built from the top bar: a place offered, a measure, a face's material, a face clicked in the view, each undone;
// composing in it closes the creator.
#include <array>
#include <cmath>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/widgets/modal.hpp"
#include "app/widgets/music_text.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/places.hpp"
#include "constants/session.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/studio_layout.hpp"
#include "app/room/room_camera.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "kit/vector_math.hpp"
#include "scene/geometry/room_meshes.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/listening.hpp"
#include "models/repeat_span.hpp"
#include "models/place_preset.hpp"
#include "models/room_face.hpp"
#include "models/room_mesh.hpp"
#include "models/room_polygon.hpp"
#include "models/section.hpp"
#include "models/shoebox_room.hpp"
#include "session/conductor/song_compiler.hpp"
#include "session/parts/part_list_editor.hpp"
#include "support/mouse_events.hpp"
#include "support/simulated_studio.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;

Section section(const char* name, int part)
{
    Section s;
    s.name = name;
    s.variants = {{{part}}};
    return s;
}

// where row `row` of a card lies, in the card
juce::Point<float> row_point(std::size_t row)
{
    return {static_cast<float>(ui::conductor::CARD_WIDTH) / 2.0f,
            static_cast<float>(ui::conductor::CARD_HEADER + ui::conductor::PART_ROW * static_cast<int>(row) +
                               ui::conductor::PART_ROW * 3 / 4)};
}
} // namespace

int main()
{
    test::TestReport report("studio_view");
    const juce::ScopedJuceInitialiser_GUI juce;
    ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    {
        ui::StudioAudio audio(test::simulated_studio(RATE, BLOCK), false);
        audio.open_now(RATE, BLOCK);
        StudioSession& session = *audio.session();
        session.wait_idle();
        ui::StudioView view(audio);
        view.setSize(ui::layout::WINDOW_WIDTH, ui::layout::WINDOW_HEIGHT);
        ui::ConductorStrip& strip = view.conductor().strip();

        handpan::HandPanPart groove{"Groove", handpan::PatternEditor::blank({4, 4}, 1)};
        groove.pattern.hits = {{0, 0}, {8, 3}};
        session.set_parts(0, {groove});
        Conductor piece; // a bar each: the intro at 0, the verse at 4, the outro at 8 (quarter notes)
        piece.sections = {section("Intro", 0), section("Verse", Section::NO_PART), section("Outro", 0)};
        session.set_conductor(piece);
        session.transport().play();
        view.refresh();

        std::array<float, BLOCK> left{}, right{};
        std::array<float*, 2> outputs{left.data(), right.data()};
        double now = 0.0;
        const auto run = [&](double seconds) {
            for (const double end = now + seconds; now < end; now += BLOCK / RATE)
            {
                audio.process(outputs.data(), 2, BLOCK);
                view.advance(now);
            }
        };
        run(2.0);

        ui::SectionCard& verse = *strip.card(1);
        const juce::Point<float> first_row = row_point(0);
        strip.mouseDoubleClick(test::mouse(verse, first_row, first_row, test::LEFT, false, 2));
        ui::RollPanel& panel = view.roll_panel();
        const std::vector<handpan::HandPanPart>& parts = test::pan(session.setup().project.instruments[0]).parts;
        report.expect(parts.size() == 2 && session.setup().project.conductor.sections[1].part_of(0) == 1 &&
                          panel.section() == 1 && panel.roll().part() == 1,
                      "a double click on a rest row: a new part played there, composed");
        report.expect(session.listening() == Listening{1, Listening::TUTTI, 0} && !session.setup().project.conductor.loop &&
                          session.played_conductor().loop,
                      "the card looped with all its instruments, in the variant composed, the conductor unchanged");
        run(0.05);
        report.expect(session.transport().shown_beat() < 1.0, "the card played from its start");

        panel.hand_pan_roll()->change([](handpan::Pattern& p) { p.hits.push_back({4, 2}); });
        report.expect(test::pan(session.setup().project.instruments[0]).parts[1].pattern.hits.size() == 1,
                      "a hit drawn: in the card's part at once");
        run(6.0); // longer than the piece: the clock runs on, looped on the card
        panel.leave();
        run(0.05);
        const double back = session.transport().shown_beat();
        report.expect(session.listening() == Listening{} && back >= 4.0 && back < 4.2 &&
                          session.transport().shown_playing() && session.part_beat(0, 1, back) >= 0.0,
                      "left: the clock at the card's start in the piece, still playing, its part heard there");

        view.compose(0, 1);
        ui::SectionCard& outro = *strip.card(2);
        const juce::Point<float> body{static_cast<float>(ui::conductor::CARD_WIDTH) / 2.0f, 4.0f};
        strip.mouseDown(test::mouse(outro, body, body, test::LEFT, false));
        strip.mouseUp(test::mouse(outro, body, body, test::LEFT, false));
        report.expect(panel.section() == 2 && session.listening().section == 2 && panel.roll().part() == 0,
                      "while composing, a click on another card composes the instrument's part there");
        outro.on_part(0, 1);
        report.expect(session.setup().project.conductor.sections[2].part_of(0) == 1 && panel.roll().part() == 1,
                      "a card's part chosen in place: the roll's");
        outro.remove_button().onClick();
        const bool asked = view.question() != nullptr && session.setup().project.conductor.sections.size() == 3;
        view.answer(-1);
        report.expect(asked && session.setup().project.conductor.sections.size() == 3,
                      "a card's remove button asks first; closed unanswered, the card kept");
        outro.on_remove();
        report.expect(session.setup().project.conductor.sections.size() == 2 && panel.section() == Listening::PIECE &&
                          session.listening() == Listening{},
                      "the card composed removed: the roll left");

        strip.card(0)->on_bars(1);
        strip.card(0)->on_repeats(1);
        strip.card(0)->on_signature(1);
        const Section& intro = session.setup().project.conductor.sections[0];
        report.expect(intro.bars == 2 && intro.repeats == 2 && !(intro.signature == TimeSignature{}),
                      "a card's bars, repeats and signature chosen in place");

        const int whole = view.getHeight();
        view.set_conductor_height(whole);
        const int tallest = view.conductor().getHeight();
        view.set_conductor_height(1);
        report.expect(tallest > ui::conductor::PANEL_HEIGHT && tallest < whole - ui::layout::ROOM_MIN + 1 &&
                          view.conductor().getHeight() == ui::conductor::PANEL_MIN,
                      "the conductor made taller or shorter, within the room's least height and its own");
        view.set_conductor_height(ui::conductor::PANEL_HEIGHT);

        view.set_players_height(whole);
        const int players_tallest = view.stand().getHeight();
        view.set_players_height(1);
        report.expect(players_tallest > ui::stand::PLAYERS_HEIGHT &&
                          view.panel().getHeight() >= ui::stand::PICKED_MIN &&
                          view.stand().getHeight() == ui::stand::PLAYERS_MIN,
                      "the players made taller or shorter, within the instrument picked's least height and their own");
        view.set_players_height(ui::stand::PLAYERS_HEIGHT);

        ui::RoomView& room = view.room();
        const juce::Point<float> dial = room.dial().getCentre();
        const juce::Point<float> aside = dial + juce::Point<float>(room.dial().getWidth() / 3.0f, 0.0f);
        room.mouseDown(test::mouse(room, aside, aside, test::LEFT, false));
        room.mouseUp(test::mouse(room, aside, aside, test::LEFT, false));
        const bool turned = !(session.setup().project.listener == session::FIRST_LISTENER);
        room.mouseDoubleClick(test::mouse(room, dial, dial, test::LEFT, false));
        report.expect(turned && session.setup().project.listener == session::FIRST_LISTENER,
                      "a double click in the head's dial: the listener back where the studio starts them");

        // a variant of the intro: a copy of its groove, composed alone, played last
        ui::SectionCard& first_card = *strip.card(0);
        first_card.on_add_variant();
        const Section& varied = session.setup().project.conductor.sections[0];
        const int copy = varied.part_of(0, 1);
        report.expect(varied.variant_count() == 2 && strip.shown_variant(0) == 1 && copy >= 0 &&
                          PartListEditor::name(session.setup().project.instruments[0].body, copy) == "Groove B",
                      "a card's variant made: a copy of its parts, shown");
        strip.compose_row(0, 0);
        panel.hand_pan_roll()->change([](handpan::Pattern& p) { p.hits.push_back({14, 5}); });
        report.expect(panel.section() == 0 && panel.roll().part() == copy &&
                          session.listening() == Listening{0, Listening::TUTTI, 1} &&
                          test::pan(session.setup().project.instruments[0]).parts[0].pattern.hits.size() == 2,
                      "the variant composed: its copy changed alone, it alone looped");
        strip.card(0)->on_order(1, 1);
        report.expect(session.setup().project.conductor.sections[0].variant_at(1) == 1,
                      "the variant a repeat plays chosen on the card");
        strip.card(0)->on_remove_variant(1);
        report.expect(session.setup().project.conductor.sections[0].variant_count() == 1 && session.listening().variant == 0 &&
                          panel.roll().part() == 0,
                      "the variant composed removed: the roll back on A");
        panel.leave();

        // the master card: each repeat in the piece's order; a click in the intro's second repeat plays from there,
        // its card ringing that repeat's letter
        ui::MasterCard& master = view.conductor().master();
        const std::vector<RepeatSpan> repeats = SongCompiler::repeats(session.setup().project.conductor);
        const RepeatSpan second = repeats[1];
        const juce::Point<float> at{master.x_of(second.start + second.length / 2.0),
                                    static_cast<float>(master.getHeight()) / 2.0f};
        master.mouseDown(test::mouse(master, at, at, test::LEFT, false));
        run(0.05);
        ui::SectionCard& intro_card = *strip.card(0);
        report.expect(master.columns() == repeats && second.section == 0 && second.repeat == 1 &&
                          master.playing() == 1 && intro_card.order().playing() == 1 &&
                          intro_card.variants().playing() == 0 && strip.card(1)->order().playing() == -1 &&
                          master.tooltip_at(at).startsWith("Intro, repeat 2 of 2, variant A"),
                      "the master card: each repeat in the piece's order, told by its tooltip; a click plays from "
                      "there, its card ringing the repeat playing");

        // a card folded: narrow, drawn with its letter playing; no step (undone and redone, still folded)
        intro_card.fold_button().onClick();
        const bool narrow = intro_card.folded() && intro_card.getWidth() == ui::conductor::FOLDED_WIDTH &&
                            intro_card.getTooltip().contains("folded") &&
                            strip.card(1)->getX() == ui::conductor::FOLDED_WIDTH + ui::spacing::MD;
        strip.createComponentSnapshot(strip.getLocalBounds());
        view.undo();
        view.redo();
        const bool kept = strip.card(0)->folded();
        strip.card(0)->fold_button().onClick();
        report.expect(narrow && kept && strip.card(0)->getWidth() == ui::conductor::CARD_WIDTH,
                      "a card folded: narrow, the next one beside it; no step of the undo; unfolded back");
        run(0.02);
        report.expect(view.room().state(0) == juce::String::fromUTF8("Intro \xc2\xb7 Groove"),
                      "over the instrument in the room, while the piece plays: its card and its part");

        session.transport().locate(0.5);
        run(0.05);
        view.open_instrument(0);
        report.expect(panel.section() == 0, "the hand pan double-clicked in the room: the card playing composed");
        panel.leave();
        run(1.0); // back at the listener's eyes

        // the space bar: the piece stopped, then played again
        const bool was_playing = session.transport().shown_playing();
        view.play_or_stop();
        run(0.05);
        const bool stopped = !session.transport().shown_playing();
        view.play_or_stop();
        run(0.05);
        report.expect(was_playing && stopped && session.transport().shown_playing(),
                      "play or stop (the space bar): the piece stopped, then played");

        // an instrument Shift-dragged: its player turned where they stand, their stand round them, one step
        const auto& project = session.setup().project;
        const juce::ModifierKeys shift{juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier};
        const juce::ModifierKeys ctrl{juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::commandModifier};
        int guided = 0; // the gestures whose guides showed while they lasted (drawn), and went with them
        const auto drag = [&](juce::ModifierKeys mods, juce::Point<float> by) {
            const juce::Point<float> from = *room.seen_at(0), to = from + by;
            room.mouseDown(test::mouse(room, from, from, mods, false));
            room.mouseDrag(test::mouse(room, to, from, mods, true));
            const bool shown = room.guiding();
            room.createComponentSnapshot(room.getLocalBounds()); // drawn, guides and all
            room.mouseUp(test::mouse(room, to, from, mods, true));
            guided += shown && !room.guiding() ? 1 : 0;
        };
        const Pose stood = project.players[0].place, held = project.instruments[0].pose;
        drag(shift, {60.0f, 0.0f});
        const bool turned_stand = project.players[0].place.position == stood.position &&
                                  project.players[0].place.yaw != stood.yaw &&
                                  project.instruments[0].pose.yaw != held.yaw;
        view.undo();
        report.expect(turned_stand && project.players[0].place == stood && project.instruments[0].pose == held,
                      "an instrument Shift-dragged: its player turned where they stand, the stand with them; one "
                      "step undone");

        // Ctrl-dragged up: raised on its stand, once its player stands
        session.set_posture(0, Posture::standing);
        view.refresh();
        const double standing = project.instruments[0].pose.position.z;
        drag(ctrl, {0.0f, -20.0f});
        const bool raised = project.instruments[0].pose.position.z > standing &&
                            project.players[0].place.position == stood.position;
        view.undo();
        drag(ctrl.withFlags(juce::ModifierKeys::altModifier), {0.0f, -20.0f});
        const bool lifted = project.instruments[0].pose.position.z > standing;
        view.undo();
        report.expect(raised && lifted && project.instruments[0].pose.position.z == standing,
                      "an instrument Ctrl-dragged up: raised on its stand, its player where they were; with Alt too, "
                      "its whole stand; each one step undone");
        drag(juce::ModifierKeys::leftButtonModifier, {30.0f, 10.0f});
        view.undo();
        report.expect(guided == 4, "the guides of each stand's gesture (turned, raised, lifted, moved) shown while it "
                                   "lasts, gone with it");

        // stopped: over the instrument, its scale
        view.play_or_stop();
        run(0.05);
        report.expect(!session.transport().shown_playing() &&
                          view.room().state(0) ==
                              juce::String(
                                  handpan::ScaleFinder::name(test::pan(project.instruments[0]).settings.notes)),
                      "over the instrument in the room, stopped: its scale");

        // a second hand pan: picked by a click on its row of a card, then the first by a click on it in the room
        const auto added = session.add_hand_pan(session.add_player(), test::pan(project.instruments[0]).settings.notes);
        view.refresh();
        const juce::Point<float> second_row = row_point(1);
        strip.mouseDown(test::mouse(*strip.card(0), second_row, second_row, test::LEFT, false));
        strip.mouseUp(test::mouse(*strip.card(0), second_row, second_row, test::LEFT, false));
        const bool row_picked = added == 1 && view.stand().picked() == 1 && view.panel().picked() == 1 &&
                                room.picked() == 1 && view.conductor().master().picked() == 1;
        const juce::Point<float> first_seen = *room.seen_at(0);
        room.mouseDown(test::mouse(room, first_seen, first_seen, test::LEFT, false));
        room.mouseUp(test::mouse(room, first_seen, first_seen, test::LEFT, false));
        report.expect(row_picked && view.stand().picked() == 0 && view.panel().picked() == 0 && room.picked() == 0 &&
                          view.conductor().master().picked() == 0,
                      "the instrument picked the same everywhere: on a card's row, then in the room");

        // the navigator beside the roll: the other's notes ticked away and back, another card, another instrument
        session.set_parts(1, {groove});
        strip.card(0)->on_part(1, 1); // the second hand pan plays the groove on the intro
        view.compose(0, 0);
        ui::RollNavigator& navigator = panel.navigator();
        const bool at_first = session.ghost_shown(0, 1);
        const bool heard_first = !panel.roll().ghosts().empty();
        navigator.click(navigator.box_point(1));
        const bool ticked = session.ghost_shown(0, 1) != at_first && panel.roll().ghosts().empty() == heard_first;
        navigator.click(navigator.box_point(1));
        const bool unticked = session.ghost_shown(0, 1) == at_first && !panel.roll().ghosts().empty() == heard_first;
        navigator.click(navigator.card_point(1));
        const bool carded = panel.section() == 1 && panel.instrument() == 0;
        navigator.click(navigator.instrument_point(1));
        report.expect(heard_first == at_first && ticked && unticked && carded && panel.instrument() == 1 &&
                          panel.section() == 1 && view.stand().picked() == 1,
                      "the navigator: the other's notes shown or hidden by its box, another card composed, another "
                      "instrument composed and picked");

        // the roll's header: the part chosen in place, renamed by its pencil, the bars stepped (no list to open)
        handpan::HandPanPart other = groove;
        other.name = "Second";
        session.set_parts(1, {groove, other});
        view.compose(1, 0);
        ui::RollHeader& header = panel.header();
        const bool named = header.parts().text() == juce::String(groove.name) && header.bars().pencil().isEmpty();
        header.parts().on_step(1);
        const bool stepped = panel.roll().part() == 1 && header.parts().text() == "Second" &&
                             session.setup().project.conductor.sections[0].part_of(1, 0) == 1;
        header.parts().on_step(1); // already the last part
        const bool last_held = panel.roll().part() == 1;
        const juce::Point<float> pencil = header.parts().pencil().getCentre();
        header.parts().mouseUp(test::mouse(header.parts(), pencil, pencil, test::LEFT, false));
        const bool editing = header.parts().editor().isVisible();
        header.parts().editor().setText("Renamed", juce::dontSendNotification);
        header.parts().editor().onReturnKey();
        const bool renamed = test::pan(session.setup().project.instruments[1]).parts[1].name == "Renamed" &&
                             header.parts().text() == "Renamed" && !header.parts().editor().isVisible();
        const int bars = test::pan(session.setup().project.instruments[1]).parts[1].pattern.bars;
        header.bars().on_step(1);
        const int more = test::pan(session.setup().project.instruments[1]).parts[1].pattern.bars;
        report.expect(named && stepped && last_held && editing && renamed && more > bars &&
                          header.bars().text() == ui::MusicText::bars(more),
                      "the roll's header: the part stepped in place and played by the card, renamed by its pencil, "
                      "its bars stepped");
        panel.leave();

        // the room built (step one of a project): opened from the top bar, a place offered, a measure, a face
        const juce::Point<float> room_text = view.top_bar().room_area().getCentre();
        view.top_bar().mouseUp(test::mouse(view.top_bar(), room_text, room_text, test::LEFT, false));
        ui::RoomCreator* creator = view.room_creator();
        report.expect(creator != nullptr && creator->isVisible() && creator->getParentComponent() != nullptr,
                      "the room's text in the top bar: the room built");
        if (creator != nullptr)
        {
            const ShoeboxRoom before = session.setup().project.room;
            const PlacePreset& booth = places::PRESETS[2];
            const juce::Point<float> offered = creator->place_point(2);
            creator->mouseUp(test::mouse(*creator, offered, offered, test::LEFT, false));
            const StudioProject& built = session.setup().project;
            const bool started = built.room.size == booth.size && built.room_name == booth.name &&
                                 built.listener.position.x <= booth.size.x;
            creator->measure(0).on_step(1);
            const double longer = session.setup().project.room.size.x;
            const auto floor = static_cast<std::size_t>(RoomFace::floor);
            const SurfaceMaterialId floored = session.setup().project.room.faces[floor];
            creator->face(RoomFace::floor).on_step(1);
            const bool faced =
                session.setup().project.room.faces[floor] != floored && creator->picked() == RoomFace::floor;
            // a face clicked in the view: the one its row changes
            ui::PlaceView& place = creator->view();
            std::optional<RoomFace> seen;
            juce::Point<float> on;
            for (int y = 0; y < place.getHeight() && !seen; y += 8)
                for (int x = 0; x < place.getWidth() && !seen; x += 8)
                    if ((seen = place.face_at(on = {static_cast<float>(x), static_cast<float>(y)})))
                        break;
            if (seen)
                place.mouseUp(test::mouse(place, on, on, test::LEFT, false));
            const bool clicked = seen && creator->picked() == seen;
            const bool undone = view.undo() && view.undo() && view.undo() &&
                                session.setup().project.room == before;
            report.expect(started && longer > booth.size.x && faced && clicked && undone,
                          "the room built: a place offered taken whole, a measure stepped, a face's material stepped "
                          "and picked, a face clicked in the view picked; each a step undone");
            // a handle dragged two metres out of its face: the room longer by them, one step; the back wall's carries
            // what is inside along (it stays where it stands in the place)
            const auto pull = [&](RoomFace face, double metres) {
                const ui::RoomCamera eyes = place.camera();
                const RoomMesh mesh = RoomMeshes::of(session.setup().project.room);
                const RoomPolygon& wall = mesh.faces[static_cast<std::size_t>(face)];
                const Vector3 centre = RoomMeshes::centre(wall);
                const auto from = place.handle_point(face);
                const auto to = eyes.project(
                    VectorMath::subtract(centre, VectorMath::scale(RoomMeshes::normal(wall), metres)));
                if (!from || !to)
                    return false;
                place.mouseDown(test::mouse(place, *from, *from, test::LEFT, false));
                place.mouseDrag(test::mouse(place, *to, *from, test::LEFT, true));
                place.mouseUp(test::mouse(place, *to, *from, test::LEFT, true));
                return true;
            };
            const Vector3 sized = session.setup().project.room.size;
            const double player_x = session.setup().project.players[0].place.position.x;
            const bool pulled = pull(RoomFace::front, 2.0);
            const Vector3 longer_room = session.setup().project.room.size;
            const bool front_out = pulled && std::fabs(longer_room.x - sized.x - 2.0) < 0.15 &&
                                   longer_room.y == sized.y && creator->picked() == RoomFace::front &&
                                   session.setup().project.players[0].place.position.x == player_x;
            const bool undone_once = view.undo() && session.setup().project.room.size == sized;
            const bool back_pulled = pull(RoomFace::back, 2.0);
            const double grown = session.setup().project.room.size.x - sized.x;
            const bool back_out = back_pulled && grown > 1.8 &&
                                  std::fabs(session.setup().project.players[0].place.position.x - player_x - grown) <
                                      1e-9;
            const bool back_undone = view.undo() && session.setup().project.room.size == sized;
            report.expect(front_out && undone_once && back_out && back_undone,
                          "a wall's handle dragged two metres out: the room longer by them, one step undone; the back "
                          "wall's carries the players along (they stay where they stood in the place)");

            // the listener's head dragged across the floor
            const Pose heard_at = session.setup().project.listener;
            const auto head = place.listener_point();
            const auto beside = place.camera().project(
                {heard_at.position.x + 1.0, heard_at.position.y - 1.0, heard_at.position.z});
            if (head && beside)
            {
                place.mouseDown(test::mouse(place, *head, *head, test::LEFT, false));
                place.mouseDrag(test::mouse(place, *beside, *head, test::LEFT, true));
                place.mouseUp(test::mouse(place, *beside, *head, test::LEFT, true));
            }
            const Vector3 walked = session.setup().project.listener.position;
            report.expect(head && beside && std::fabs(walked.x - heard_at.position.x - 1.0) < 1e-6 &&
                              std::fabs(walked.y - heard_at.position.y + 1.0) < 1e-6 && walked.z == heard_at.position.z,
                          "the listener's head dragged a metre on and a metre right across the floor");

            // composing in it at once: the listener stays where they were put, even as the head is turned in the room
            // afterwards (the room's view reads their place from the session, not from what it drew before)
            creator->done().onClick();
            view.settle(); // the next frame
            ui::RoomView& room_seen = view.room();
            const juce::Point<float> sideways =
                room_seen.dial().getCentre().translated(room_seen.dial().getWidth() / 2.0f, 0.0f);
            room_seen.mouseDown(test::mouse(room_seen, sideways, sideways, test::LEFT, false));
            room_seen.mouseUp(test::mouse(room_seen, sideways, sideways, test::LEFT, false));
            report.expect(view.room_creator() == nullptr && session.setup().project.listener.position == walked,
                          "composing in the room at once, the head turned afterwards: the listener stays where they "
                          "were put");

            // composing in it keeps the room as one step
            view.build_room();
            const PlacePreset& hall = places::PRESETS[4];
            ui::RoomCreator& built_again = *view.room_creator();
            const juce::Point<float> offered_hall = built_again.place_point(4);
            built_again.mouseUp(test::mouse(built_again, offered_hall, offered_hall, test::LEFT, false));
            built_again.done().onClick();
            view.settle();
            const bool composed = view.room_creator() == nullptr && session.setup().project.room.size == hall.size;
            const bool one_step = view.undo() && session.setup().project.room == before;

            // its cross drops everything done in it, the listener where it was
            view.build_room();
            const Pose heard_before = session.setup().project.listener;
            ui::RoomCreator& again = *view.room_creator();
            again.mouseUp(test::mouse(again, offered_hall, offered_hall, test::LEFT, false));
            again.face(RoomFace::floor).on_step(1);
            session.move_listener({{2.0, 2.0, heard_before.position.z}, heard_before.yaw});
            ui::Modal* dialog = nullptr;
            for (juce::Component* child : view.getChildren())
                if (auto* found = dynamic_cast<ui::Modal*>(child))
                    dialog = found;
            if (dialog != nullptr)
                dialog->on_close();
            view.settle();
            report.expect(composed && one_step && dialog != nullptr && view.room_creator() == nullptr &&
                              session.setup().project.room == before &&
                              session.setup().project.listener == heard_before,
                          "composing in this room: kept, one step undone; its dialog's cross: all of it dropped, the "
                          "listener back; the creator closed at the next frame either way");
        }
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return report.finish();
}
