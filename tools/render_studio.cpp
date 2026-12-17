// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window, saved for Anthony to look at in renders/studio.png at the root (and for the README): the first
// session (app/studio_application.hpp) opened without a sound card at 48 kHz, blocks of 128, given two parts (a groove,
// a fill) and four cards (an intro and a verse on the groove, the fill twice, an outro played twice, its second time a
// variant: the fill), the piece played for three seconds, the window drawn as its display would draw it then
// (renders/studio.png); then the view dived into the hand pan, the verse's groove composed in the roll while the verse
// loops (renders/studio_roll.png); then the room alone from the player's place, two steps apart, the groove's notes on
// the hand pan as they are played (renders/studio_played_0.png to 3). Its stand: the first player at two hand pans, a
// second player beside them at a D Celtic minor. Then the same project opened on a machine that plays two of its three
// hand pans: the dialog that chooses which (renders/studio_load.png). Between them, back at the listener's eyes, the
// guides of a stand's gestures while they last: the first player moved, turned, then standing and their hand pan raised
// (renders/studio_guide_move.png, studio_guide_turn.png, studio_guide_raise.png). Then the room built, step one of a
// project, as it is (renders/studio_room.png), its front wall's handle held two metres out (studio_room_handle.png),
// and started from the live room offered (studio_room_live.png). Then a didgeridoo given to the second player by its
// button on their card (renders/studio_didgeridoo.png, the column alone in studio_didgeridoo_card.png, its panel in
// studio_didgeridoo_panel.png), its roll playing the listening performance's first bars (studio_didgeridoo_roll.png),
// two bars chosen on its ruler (studio_didgeridoo_profiles.png), met in the room (studio_didgeridoo_room.png), on its
// stand once its player stands (studio_didgeridoo_stand.png), drawn alone for the chooser's card
// (studio_didgeridoo_picture.png), taken away again.
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/roll/didgeridoo_roll.hpp"
#include "app/roll/roll_panel.hpp"
#include "app/room/instrument_figures.hpp"
#include "app/widgets/instrument_picture.hpp"
#include "app/widgets/player_card.hpp"
#include "app/widgets/room_view.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/parts/part_list_editor.hpp"
#include "tools/didgeridoo_song.hpp"
#include "constants/angles.hpp"
#include "constants/places.hpp"
#include "kit/vector_math.hpp"
#include "models/room_mesh.hpp"
#include "scene/geometry/room_meshes.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/load.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "session/kinds/hand_pan_session.hpp"
#include "models/conductor.hpp"
#include "models/section_variant.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "constants/ui/studio_layout.hpp"
#include "tests/support/mouse_events.hpp"
#include "tools/png_capture.hpp"

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 1125;      // three seconds
constexpr int DIVE_BLOCKS = 375;  // one second: the view dived, the groove playing alone
constexpr double FRAME = 1.0 / 60.0; // s
constexpr int PLAYED_SHOTS = 4;         // the room alone, from the player's place, while the groove plays
constexpr int PLAYED_SHOT_BLOCKS = 117; // two steps of the groove at 96 BPM apart
const juce::Point<float> GUIDE_MOVE{-90.0f, -25.0f}; // px the pointer goes, moving the stand
const juce::Point<float> GUIDE_TURN{-120.0f, 0.0f};  // turning it (30 degrees)
const juce::Point<float> GUIDE_RAISE{0.0f, -40.0f};  // raising the hand pan
constexpr std::size_t LIVE_ROOM = 3; // the live room, among the places offered
constexpr int SONG_BARS_SHOWN = 8; // the didgeridoo's roll: its attack, its groove and its first toots
constexpr double CHOSEN_FROM = 16.5; // beats: a stretch dragged on its ruler, from inside bar 5...
constexpr double CHOSEN_TO = 23.5;   // ...to inside bar 6
static_assert(grms::places::PRESETS[LIVE_ROOM].name == "Live room");
constexpr double PULLED = 2.0; // m: the front wall's handle held this far out
constexpr double PLAYED_PANS = 2.5; // the machine plays this many hand pans' points: two of the three, not the third
// a groove of one bar: the ding on the beats, two fields between, a muted note, an octave harmonic
grms::handpan::HandPanPart groove()
{
    using grms::handpan::HitKind;
    grms::handpan::HandPanPart part{"Groove", grms::handpan::PatternEditor::blank({4, 4}, 1)};
    part.pattern.hits = {{0, 0, 0.0, 0.0, 0.9},  {4, 3, 0.2, 0.0, 0.6},  {6, 5, 0.0, 0.3, 0.4},
                         {8, 0, 0.0, 0.0, 0.8},  {10, 4, 0.0, 0.0, 0.5}, {12, 3, 0.0, 0.0, 0.6, grms::HandChoice::automatic, HitKind::muted},
                         {14, 6, 0.0, 0.0, 0.7, grms::HandChoice::automatic, HitKind::harmonic_octave}};
    return part;
}

// an answer of one bar on another hand pan: four low notes then high ones, heard under the groove composed
grms::handpan::HandPanPart answer()
{
    grms::handpan::HandPanPart part{"Answer", grms::handpan::PatternEditor::blank({4, 4}, 1)};
    const int fields[] = {8, 7, 1, 6};
    for (int k = 0; k < 4; ++k)
        part.pattern.hits.push_back({2 + 4 * k, fields[k], 0.0, 0.0, 0.6});
    return part;
}

// a fill of one bar: a run up the fields
grms::handpan::HandPanPart fill()
{
    grms::handpan::HandPanPart part{"Fill", grms::handpan::PatternEditor::blank({4, 4}, 1)};
    for (int step = 0; step < 16; step += 2)
        part.pattern.hits.push_back({step, 1 + step / 2, 0.0, 0.0, 0.3 + 0.08 * (step / 2)});
    return part;
}

grms::Section section(const char* name, int bars, int part, int repeats = 1)
{
    grms::Section s;
    s.name = name;
    s.bars = bars;
    s.repeats = repeats;
    s.variants = {{{part}}};
    return s;
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juce;
    grms::ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    {
        grms::ui::StudioAudio audio(grms::ui::StudioApplication::first_setup(), false);
        audio.open_now(RATE, BLOCK);
        audio.session()->wait_idle(); // the scene designed, as the sound card would hear it a moment after opening
        grms::ui::StudioView view(audio);
        view.setSize(grms::ui::layout::WINDOW_WIDTH, grms::ui::layout::WINDOW_HEIGHT);
        grms::StudioSession& session = *audio.session();
        session.set_parts(0, {groove(), fill()});
        grms::Conductor piece;
        piece.sections = {section("Intro", 2, 0), section("Verse", 4, 0), section("Fill", 1, 1, 2),
                          section("Outro", 2, 0)};
        piece.sections[3].repeats = 2; // the outro twice, its fill the second time
        piece.sections[3].variants.push_back(grms::SectionVariant{{1}});
        piece.sections[3].order = {0, 1};
        piece.sections[2].folded = true; // a card folded to its narrow view
        session.set_conductor(piece);
        session.set_tempo(96.0);
        const std::vector<int> kurd(grms::handpan::D_KURD.begin(), grms::handpan::D_KURD.end());
        session.add_hand_pan(0, kurd);
        const std::size_t second = session.add_player();
        session.add_hand_pan(second, grms::handpan::SCALES[1].notes());
        // the verse played by all three: the groove, the fill on the second hand pan, an answer on the third (the
        // roll composing the groove shows the other two under it)
        session.set_parts(1, {fill()});
        session.set_parts(2, {answer()});
        piece.sections[1].variants[0].parts = {0, 0, 0};
        session.set_conductor(piece);
        session.wait_idle();
        session.transport().play();
        view.refresh();

        std::vector<float> left(BLOCK), right(BLOCK);
        std::array<float*, 2> outputs{left.data(), right.data()};
        double seconds = 0.0, next_frame = 0.0;
        // `blocks` played, the view drawn at each frame of its display
        const auto play = [&](int blocks) {
            for (int b = 0; b < blocks; ++b)
            {
                audio.process(outputs.data(), 2, BLOCK);
                seconds += BLOCK / RATE;
                if (seconds >= next_frame)
                {
                    view.advance(seconds);
                    next_frame += FRAME;
                }
            }
        };
        const auto capture = [](juce::Component& component, const char* name) {
            return grms::tools::capture_png(component, juce::File(GRMS_RENDERS_DIR).getChildFile(name));
        };
        play(BLOCKS);
        if (!capture(view, "studio.png"))
            return 1;

        // dived into the hand pan, composing its groove while it plays alone
        view.compose(0, 1);
        play(DIVE_BLOCKS);
        if (!capture(view, "studio_roll.png"))
            return 1;

        // the room alone, from the player's place: the notes of the groove on the hand pan as they are played
        grms::ui::RoomView* room = nullptr;
        grms::ui::RollPanel* roll = nullptr;
        for (juce::Component* child : view.getChildren())
        {
            if (auto* found = dynamic_cast<grms::ui::RoomView*>(child))
                room = found;
            if (auto* found = dynamic_cast<grms::ui::RollPanel*>(child))
                roll = found;
        }
        if (room == nullptr || roll == nullptr)
            return 1;
        for (int shot = 0; shot < PLAYED_SHOTS; ++shot)
        {
            play(PLAYED_SHOT_BLOCKS);
            const std::string name = "studio_played_" + std::to_string(shot) + ".png";
            if (!capture(*room, name.c_str()))
                return 1;
        }

        // back at the listener's eyes: each gesture of the first player's stand held while its guides are drawn
        roll->leave();
        play(DIVE_BLOCKS);
        const auto guide = [&](juce::ModifierKeys mods, juce::Point<float> by, const char* name) {
            const juce::Point<float> from = *room->seen_at(0), to = from + by;
            room->mouseDown(grms::test::mouse(*room, from, from, mods, false));
            room->mouseDrag(grms::test::mouse(*room, to, from, mods, true));
            const bool drawn = room->guiding() && capture(*room, name);
            room->mouseUp(grms::test::mouse(*room, to, from, mods, true));
            view.undo();
            return drawn;
        };
        const juce::ModifierKeys shift = grms::test::LEFT.withFlags(juce::ModifierKeys::shiftModifier);
        session.set_posture(0, grms::Posture::standing);
        view.refresh();
        if (!guide(grms::test::LEFT, GUIDE_MOVE, "studio_guide_move.png") ||
            !guide(shift, GUIDE_TURN, "studio_guide_turn.png") ||
            !guide(grms::test::COMMAND, GUIDE_RAISE, "studio_guide_raise.png"))
            return 1;

        // the room built, step one of a project: as it is, then started from the live room offered
        view.build_room();
        grms::ui::RoomCreator* creator = view.room_creator();
        if (creator == nullptr || !capture(view, "studio_room.png"))
            return 1;
        // the front wall's handle held two metres out, its measure told
        grms::ui::PlaceView& place = creator->view();
        const grms::RoomMesh mesh = grms::RoomMeshes::of(session.setup().project.room);
        const grms::RoomPolygon& front = mesh.faces[static_cast<std::size_t>(grms::RoomFace::front)];
        const auto held = place.handle_point(grms::RoomFace::front);
        const auto pulled = place.camera().project(grms::VectorMath::subtract(
            grms::RoomMeshes::centre(front), grms::VectorMath::scale(grms::RoomMeshes::normal(front), PULLED)));
        if (!held || !pulled)
            return 1;
        place.mouseDown(grms::test::mouse(place, *held, *held, grms::test::LEFT, false));
        place.mouseDrag(grms::test::mouse(place, *pulled, *held, grms::test::LEFT, true));
        if (!capture(view, "studio_room_handle.png"))
            return 1;
        place.mouseUp(grms::test::mouse(place, *pulled, *held, grms::test::LEFT, true));
        view.undo();
        const juce::Point<float> live = creator->place_point(LIVE_ROOM);
        creator->mouseUp(grms::test::mouse(*creator, live, live, grms::test::LEFT, false));
        play(DIVE_BLOCKS);
        if (!capture(view, "studio_room_live.png"))
            return 1;
        view.undo();
        view.close_room();

        // a didgeridoo given to the second player by its button on their card
        grms::ui::PlayerCard* card = view.stand().card(second);
        if (card == nullptr)
            return 1;
        card->add_button(1).onClick();
        session.wait_idle();
        play(DIVE_BLOCKS);
        view.panel().pick(session.setup().project.instruments.size() - 1);
        if (!capture(view, "studio_didgeridoo.png") || !capture(view.stand(), "studio_didgeridoo_card.png") ||
            !capture(view.panel(), "studio_didgeridoo_panel.png"))
            return 1;
        // its roll: the listening performance's first bars, written with its profiles, played by the first card
        {
            const std::size_t blowing = session.setup().project.instruments.size() - 1;
            grms::InstrumentBody body = session.setup().project.instruments[blowing].body;
            std::get<grms::didgeridoo::DidgeridooBody>(body).parts = {grms::tools::DidgeridooSong::part()};
            grms::PartListEditor::set_bars(body, 0, SONG_BARS_SHOWN);
            session.set_parts(blowing, std::get<grms::didgeridoo::DidgeridooBody>(body).parts);
            grms::Conductor played = session.setup().project.conductor;
            grms::ConductorEditor::set_part(played, 0, blowing, 0);
            session.set_conductor(played);
            view.compose(blowing, 0);
            play(DIVE_BLOCKS);
            if (!capture(view, "studio_didgeridoo_roll.png"))
                return 1;
            // bars 5 and 6 chosen on its ruler, the profiles offered on them
            if (grms::ui::DidgeridooRoll* lanes = roll->didgeridoo_roll())
            {
                const grms::ui::LanePainter ruled = lanes->painter();
                const juce::Point<float> from(ruled.x_of(CHOSEN_FROM), ruled.ruler().getCentreY());
                const juce::Point<float> to(ruled.x_of(CHOSEN_TO), ruled.ruler().getCentreY());
                lanes->mouseDown(grms::test::mouse(*lanes, from, from, grms::test::LEFT, false));
                lanes->mouseDrag(grms::test::mouse(*lanes, to, from, grms::test::LEFT, true));
                lanes->mouseUp(grms::test::mouse(*lanes, to, from, grms::test::LEFT, true));
            }
            play(DIVE_BLOCKS);
            if (!capture(view, "studio_didgeridoo_profiles.png"))
                return 1;
            roll->leave();
            play(DIVE_BLOCKS);
        }
        // the listener's head turned to it, the room alone
        const grms::Pose heard = session.setup().project.listener;
        const grms::Vector3 blown = session.setup().project.instruments.back().pose.position;
        session.move_listener({heard.position, std::atan2(blown.y - heard.position.y, blown.x - heard.position.x) /
                                                   grms::angles::RADIANS_PER_DEGREE});
        view.refresh();
        play(DIVE_BLOCKS);
        if (!capture(*room, "studio_didgeridoo_room.png"))
            return 1;
        // its player standing: its bore on its stand; and its picture, as the chooser's card draws it
        session.set_posture(second, grms::Posture::standing);
        view.refresh();
        play(DIVE_BLOCKS);
        grms::ui::InstrumentPicture picture;
        picture.setSize(grms::ui::load::PICTURE_WIDTH, grms::ui::load::PICTURE_WIDTH);
        picture.show(grms::ui::InstrumentFigures::alone(session, session.setup().project.instruments.size() - 1));
        if (!capture(*room, "studio_didgeridoo_stand.png") || !capture(picture, "studio_didgeridoo_picture.png"))
            return 1;
        view.undo();
        view.undo();
        session.move_listener(heard);
        view.refresh();

        // the same project on a machine that plays two of its three hand pans: the share of the block left to the
        // room cut until PLAYED_PANS hand pans' points take all of it (the costs measured above kept)
        grms::StudioSetup smaller = session.setup();
        const auto points = static_cast<std::size_t>(
            PLAYED_PANS * static_cast<double>(grms::HandPanSession::points(grms::handpan::D_KURD.size())));
        smaller.scene_share *= session.load(points);
        grms::ui::StudioAudio small_audio(smaller, false);
        small_audio.open_now(RATE, BLOCK);
        small_audio.session()->wait_idle();
        grms::ui::StudioView small_view(small_audio);
        small_view.setSize(grms::ui::layout::WINDOW_WIDTH, grms::ui::layout::WINDOW_HEIGHT);
        small_view.session_opened();
        if (small_view.load_chooser() == nullptr || !capture(small_view, "studio_load.png"))
            return 1;
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return 0;
}
