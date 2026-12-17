// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A session opened (session/studio_session.hpp): the 8 m test studio, the KEMAR, 48 kHz, blocks of 128, two threads, a
// hand pan in D Kurd in front of the listener. The machine is measured at that rate and block; the scene is the hand
// pan's ten points, within half of each block; a note sent is heard; the listener moved, the scene is designed again
// and the hand pan still heard; a head not measured at the rate asked is refused. Two hand pans (D Kurd, D Celtic)
// played by one player (ticket 27): twenty points; a keyboard note only the second has is played on it (the first
// singing with it through the air, far below), one only the first has on the first; a hand pan no player of the session
// plays is refused; one of them alone, the other not heard; the player's stand gives both hands to each. A section
// listened to while it is composed: looped from its start, then the clock left at its start in the piece; the hands a
// rehearsal tells are the audio thread's: a hit told refused is refused at each loop. A didgeridoo given to the hand
// pan's player (ticket 16e): its two points in the scene, at the player's lips; a keyboard note still the hand pan's,
// nothing refused; no one blowing, it sings with the hand pan through the air, far below its drone once a card plays
// its part.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "constants/catalogue.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/room_tail.hpp"
#include "constants/rooms.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/hand.hpp"
#include "models/listening.hpp"
#include "models/room_face.hpp"
#include "models/gesture.hpp"
#include "models/played_touch.hpp"
#include "models/pose.hpp"
#include "models/shoebox_room.hpp"
#include "models/scene_design.hpp"
#include "models/stand_plan.hpp"
#include "session/players/stand_installer.hpp"
#include "models/studio_setup.hpp"
#include "modules/players/two_hands.hpp"
#include "session/kinds/hand_pan_session.hpp"
#include "session/studio_session.hpp"
#include "support/simulated_machine.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 300;

// the loudest sample heard over BLOCKS blocks, a note sent before the first
float heard(StudioSession& session, int note)
{
    session.play({0, 0, note, 100});
    std::vector<float> left(BLOCK), right(BLOCK);
    float peak = 0.0f;
    for (int b = 0; b < BLOCKS; ++b)
    {
        session.graph().process(left.data(), right.data(), BLOCK);
        for (int n = 0; n < BLOCK; ++n)
            peak = std::max({peak, std::fabs(left[static_cast<std::size_t>(n)]),
                             std::fabs(right[static_cast<std::size_t>(n)])});
    }
    return peak;
}
// how loud each instrument radiated over BLOCKS blocks, `gesture` sent before the first
std::vector<float> radiated(StudioSession& session, const Gesture& gesture, std::size_t instruments)
{
    session.play(gesture);
    std::vector<float> left(BLOCK), right(BLOCK), loudest(instruments, 0.0f);
    for (int b = 0; b < BLOCKS; ++b)
    {
        session.graph().process(left.data(), right.data(), BLOCK);
        for (std::size_t i = 0; i < instruments; ++i)
            loudest[i] = std::max(loudest[i], session.graph().radiated(i));
    }
    return loudest;
}

// what the first player's hands did over BLOCKS blocks, `gesture` sent before the first (none: nothing sent)
std::vector<PlayedTouch> touches(StudioSession& session, std::optional<Gesture> gesture = std::nullopt)
{
    if (gesture)
        session.play(*gesture);
    std::vector<float> left(BLOCK), right(BLOCK);
    for (int b = 0; b < BLOCKS; ++b)
        session.graph().process(left.data(), right.data(), BLOCK);
    std::vector<PlayedTouch> told;
    while (const std::optional<PlayedTouch> touch = session.played(0))
        told.push_back(*touch);
    return told;
}

// a note from the keyboard: for whichever of the first player's hand pans has it
Gesture keyboard(int note)
{
    Gesture gesture{ANY_INSTRUMENT, 0, note, 100};
    gesture.held = true;
    return gesture;
}
} // namespace

int main()
{
    test::TestReport report("studio_session");
    StudioSetup setup;
    setup.project.room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    setup.sample_rate = RATE;
    setup.block = BLOCK;
    setup.threads = 2;
    setup.project.listener = {{4.5, 3.0, 1.2}, 180.0};
    PlacedInstrument pan;
    test::pan(pan).settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    pan.pose = {{3.0, 3.0, 0.8}};
    setup.project.instruments.push_back(pan);

    {
        const StudioSession measured(GRMS_SADIE2_DIR, setup);
        report.expect(measured.costs().sample_rate == RATE && measured.costs().block == BLOCK &&
                          measured.costs().threads == 2 && measured.costs().model.path.value > 0.0,
                      "the machine measured at the session's rate and block, on its threads");
    }

    // the sessions that follow on a simulated machine: what they hold does not depend on how busy this one is (a
    // machine measured while others run may not hear a hand pan)
    setup.costs = test::simulated_machine(RATE, BLOCK, setup.threads, 1.0);
    StudioSession session(GRMS_SADIE2_DIR, setup);
    session.wait_idle();
    const std::shared_ptr<const SceneDesign> first = session.scene();
    report.expect(first != nullptr && first->sources.size() == handpan::D_KURD.size() + 1 && !session.scene_error(),
                  "the scene: the hand pan's ten points");
    report.expect(session.instruments().size() == 1 && session.instruments()[0].points.size() == 10,
                  "the hand pan placed, its points in its axes");
    report.expect(heard(session, handpan::D_KURD[0]) > 0.0f, "a note sent is heard");

    session.move_listener({{5.0, 2.0, 1.2}, 150.0});
    session.wait_idle();
    report.expect(session.scene() != first && !session.scene_error(), "the listener moved: the scene designed again");
    report.expect(heard(session, handpan::D_KURD[4]) > 0.0f, "and the hand pan still heard");

    // what the player's hands did, seen to the interface as they played it
    std::vector<PlayedTouch> seen = touches(session);
    report.expect(!seen.empty() && seen.back().kind == TouchKind::strike && seen.back().note == handpan::D_KURD[4] &&
                      seen.back().hand && !seen.back().refused && seen.back().instrument == 0 &&
                      seen.back().sample < session.graph().samples_played(),
                  "a strike seen: its instrument, its note, the hand that struck, before the clock");
    Gesture muted{0, 0, handpan::D_KURD[2], 90, TouchKind::strike, {0.3, -0.2}};
    muted.press = 0.8;
    muted.held = true;
    seen = touches(session, muted);
    report.expect(seen.size() >= 2 && seen[seen.size() - 2].kind == TouchKind::rest &&
                      seen.back().kind == TouchKind::strike && seen.back().hand == seen[seen.size() - 2].hand &&
                      seen.back().point == muted.point && seen[seen.size() - 2].point == muted.point &&
                      seen[seen.size() - 2].force > 0.0,
                  "a muted note seen: the strike, and its finger laid where it struck, pressing");
    seen = touches(session, Gesture{0, 0, handpan::D_KURD[2], 0, TouchKind::lift});
    report.expect(!seen.empty() && seen.back().kind == TouchKind::lift && seen.back().note == handpan::D_KURD[2],
                  "its key let go: the finger lifted, seen");
    Gesture harmonic{0, 0, handpan::D_KURD[3], 90};
    harmonic.bend = 1.0;
    harmonic.held = true;
    seen = touches(session, harmonic);
    const PlayedTouch laid = seen.size() >= 2 ? seen[seen.size() - 2] : PlayedTouch{};
    report.expect(seen.size() >= 2 && seen.back().kind == TouchKind::strike && laid.kind == TouchKind::rest &&
                      seen.back().hand && laid.hand && *seen.back().hand != *laid.hand,
                  "a harmonic seen: the other hand's finger laid on the field, then the strike");
    touches(session, Gesture{0, 0, handpan::D_KURD[3], 0, TouchKind::lift});
    Gesture far{0, 0, handpan::D_KURD[1], 100};
    far.hand = HandChoice::left;
    Gesture farther = far;
    farther.note = handpan::D_KURD[2];
    session.play(far);
    seen = touches(session, farther);
    report.expect(!seen.empty() && seen.back().refused && seen.back().note == handpan::D_KURD[2] &&
                      seen.back().hand == Hand::left && seen.back().instrument == 0,
                  "a strike the hand cannot reach in time told refused, with the hand asked");

    handpan::HandPanPart one_bar{"verse", {}};
    one_bar.pattern.hits = {{0, 0}};
    Conductor piece;
    Section intro, verse; // the intro rests; the verse, two bars, plays the part
    verse.bars = 2;
    verse.variants = {{{0}}};
    piece.sections = {intro, verse};
    session.set_parts(0, {one_bar});
    session.set_conductor(piece);
    const double in_piece = session.part_beat(0, 0, 5.0);
    std::vector<float> left(BLOCK), right(BLOCK);
    const auto clock_after = [&](int blocks) {
        for (int b = 0; b < blocks; ++b)
            session.graph().process(left.data(), right.data(), BLOCK);
        return session.transport().shown_beat();
    };
    session.transport().play();
    const double going = clock_after(100);
    session.listen({1, Listening::TUTTI});
    const double entered = clock_after(1);
    const bool looped = session.part_beat(0, 0, 2.0) == 2.0 && session.part_beat(0, 0, 9.5) == 1.5 &&
                        session.played_conductor().loop && session.played_conductor().selected_first == 1 &&
                        !session.setup().project.conductor.loop;
    session.transport().stop();
    clock_after(1);
    session.listen({});
    const double left_at = clock_after(1);
    clock_after(static_cast<int>(RATE / BLOCK)); // a second: the player's hands at rest before what follows
    report.expect(in_piece == 1.0 && going > 0.0 && entered == 0.0 && looped && left_at == 4.0 &&
                      session.part_beat(0, 0, 2.0) == -1.0,
                  "a section listened to: looped from its start (the conductor unchanged); left, the clock at its "
                  "start in the piece, where it goes on playing");

    // the ding forced on the right hand twice a sixteenth apart at 240 BPM (62.5 ms; a finger needs ~160 ms [H24]):
    // the rehearsal tells the second refused, and the audio thread refuses it at each loop
    handpan::HandPanPart fast{"fast", handpan::PatternEditor::blank({4, 4}, 1)};
    fast.pattern.hits = {{0, 0, 0.0, 0.0, 0.5, HandChoice::right}, {1, 0, 0.0, 0.0, 0.5, HandChoice::right}};
    session.set_tempo(240.0);
    session.set_parts(0, {fast});
    session.listen({1, Listening::TUTTI});
    const std::vector<std::optional<Hand>> told = session.rehearse(0, 0);
    session.refused(0); // what was refused until now, forgotten
    session.transport().play();
    const int two_loops = static_cast<int>(2.0 * RATE / BLOCK); // a bar of 4 beats at 240 BPM: 1 s
    for (int b = 0; b < two_loops; ++b)
        session.graph().process(left.data(), right.data(), BLOCK);
    session.transport().stop();
    report.expect(told == std::vector<std::optional<Hand>>{Hand::right, std::nullopt} &&
                      session.refused(0) == 2,
                  "the hand of each hit told by rehearsing the part = what the audio thread plays: the refused hit "
                  "refused at each loop");
    session.listen({});

    // the room built while composing: grown to the largest the studio holds (larger than the one the graph was made
    // in, nothing allocated again), heard; undone; shrunk below the smallest, the listener kept inside
    const std::shared_ptr<const SceneDesign> in_first = session.scene();
    const ShoeboxRoom built = session.setup().project.room;
    session.resize_room(room_tail::LARGEST_ROOM);
    session.wait_idle();
    const bool largest = session.setup().project.room.size == room_tail::LARGEST_ROOM &&
                         session.scene()->room_revision != in_first->room_revision && !session.scene_error() &&
                         heard(session, handpan::D_KURD[1]) > 0.0f;
    session.undo();
    session.wait_idle();
    const bool undone = session.setup().project.room == built && session.scene()->room == in_first->room;
    session.resize_room({1.0, 1.0, 1.0});
    session.wait_idle();
    const Pose& listener = session.setup().project.listener;
    report.expect(largest && undone && session.setup().project.room.size == rooms::SMALLEST_ROOM &&
                      listener.position.x <= rooms::SMALLEST_ROOM.x && listener.position.y <= rooms::SMALLEST_ROOM.y &&
                      !session.scene_error() && heard(session, handpan::D_KURD[2]) > 0.0f,
                  "the room built: the largest heard, undone, the smallest with the listener inside");

    // the back wall pulled two metres out: the players and the listener carried along x (they stay where they stood
    // in the place; this session's player, at the axes' origin, is also kept off the right wall), and back exactly as
    // it is undone, carried again as it is done again
    session.undo();
    const Vector3 heard_from = session.setup().project.listener.position;
    const Vector3 played_at = session.setup().project.players[0].place.position;
    session.move_room_face(RoomFace::back, 2.0);
    const auto along = [&](const Vector3& now, const Vector3& was, double x) {
        return std::fabs(now.x - was.x - x) < 1e-9 && now.y == was.y && now.z == was.z;
    };
    const bool carried = along(session.setup().project.listener.position, heard_from, 2.0) &&
                         std::fabs(session.setup().project.players[0].place.position.x - played_at.x - 2.0) < 1e-9;
    session.undo();
    const bool brought_back = session.setup().project.listener.position == heard_from &&
                              session.setup().project.players[0].place.position == played_at;
    session.redo();
    const bool carried_again = along(session.setup().project.listener.position, heard_from, 2.0);
    session.undo();
    session.wait_idle();
    report.expect(carried && brought_back && carried_again && !session.scene_error(),
                  "the back wall pulled out: the players and the listener carried along, brought back as it is "
                  "undone, carried again as it is done again");

    bool refused = false;
    try
    {
        StudioSetup unmeasured = setup;
        unmeasured.sample_rate = 22050.0;
        StudioSession wrong(GRMS_SADIE2_DIR, unmeasured);
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a head not measured at the rate asked is refused");

    StudioSetup two = setup;
    PlacedInstrument celtic;
    const auto celtic_notes = notes_of<handpan::SCALE_NOTES>(handpan::SCALES[1]);
    test::pan(celtic).settings.notes.assign(celtic_notes.begin(), celtic_notes.end());
    celtic.pose = {{3.0, 2.2, 0.8}};
    two.project.instruments.push_back(celtic);
    StudioSession both(GRMS_SADIE2_DIR, two);
    both.wait_idle();
    report.expect(both.costs() == *two.costs && both.setup().costs == two.costs,
                  "the machine's costs already known at the session's rate, block and threads: not measured again");
    report.expect(both.scene() != nullptr && both.scene()->sources.size() == 20 && !both.scene_error(),
                  "two hand pans: twenty points");
    const StandPlan stand = both.stand(0);
    report.expect(!stand.refused && stand.of(0) == TwoHands::limbs() && stand.of(1) == TwoHands::limbs(),
                  "one player's stand of two hand pans: both hands for each");
    const int c5 = 72, b_flat3 = 58; // only D Celtic has C5, only D Kurd B flat 3
    const std::vector<float> second = radiated(both, keyboard(c5), 2);
    // the first only sings with it, through the air: at least 20 dB below
    report.expect(second[1] > 0.0f && second[0] < 0.1f * second[1],
                  "a keyboard note only the second has: played on it, the first singing " +
                      std::to_string(20.0 * std::log10(second[0] / second[1])) + " dB below");
    const std::vector<float> first_only = radiated(both, keyboard(b_flat3), 2);
    report.expect(first_only[0] > 0.0f && first_only[1] < second[1], "one only the first has: played on the first");
    report.expect(both.refused(0) == 0, "nothing refused: the notes far apart in time");
    Conductor duet;
    Section together;
    together.variants = {{{0, 0}}};
    duet.sections = {together};
    both.set_parts(0, {one_bar});
    both.set_parts(1, {one_bar});
    both.set_conductor(duet);
    const bool tutti = both.part_beat(0, 0, 1.0) == 1.0 && both.part_beat(1, 0, 1.0) == 1.0;
    both.listen({0, 1});
    report.expect(tutti && both.part_beat(0, 0, 1.0) == -1.0 && both.part_beat(1, 0, 1.0) == 1.0,
                  "one instrument alone: the others not heard");
    both.listen({});
    handpan::HandPanPart first_hit{"first", handpan::PatternEditor::blank({4, 4}, 1)};
    first_hit.pattern.hits = {{0, 0, 0.0, 0.0, 0.5, HandChoice::right}};
    handpan::HandPanPart second_hit{"second", handpan::PatternEditor::blank({4, 4}, 1)};
    second_hit.pattern.hits = {{1, 0, 0.0, 0.0, 0.5, HandChoice::right}};
    both.set_tempo(240.0);
    both.set_parts(0, {first_hit});
    both.set_parts(1, {second_hit});
    const bool busy = both.rehearse(1, 0) == std::vector<std::optional<Hand>>{std::nullopt}; // both play together
    Section rest_first = together;
    rest_first.variants = {{{Section::NO_PART, 0}}};
    duet.sections = {rest_first, together};
    both.set_conductor(duet);
    const bool alone_first = both.rehearse(1, 0) == std::vector<std::optional<Hand>>{Hand::right};
    both.listen({1, Listening::TUTTI});
    report.expect(busy && alone_first && both.rehearse(1, 0) == std::vector<std::optional<Hand>>{std::nullopt},
                  "a player at two hand pans rehearsed in the section: the right hand that just struck one refuses "
                  "the other's hit, which it plays where the first rests");

    bool unplayed = false;
    try
    {
        StudioSetup orphan = two;
        orphan.project.instruments[1].player = 1;
        StudioSession wrong(GRMS_SADIE2_DIR, orphan);
    }
    catch (const std::invalid_argument&)
    {
        unplayed = true;
    }
    report.expect(unplayed, "a hand pan no player of the session plays is refused");

    // the stand changed while the graph plays: one step of the history each way
    const std::size_t pan_points_kurd = HandPanSession::points(handpan::D_KURD.size());
    StudioSession edited(GRMS_SADIE2_DIR, setup);
    edited.wait_idle();
    const bool admitted = edited.admit(0, catalogue::HAND_PAN, pan_points_kurd).admitted();
    const std::optional<std::size_t> added = edited.add_hand_pan(0, {handpan::D_KURD.begin(), handpan::D_KURD.end()});
    edited.wait_idle();
    const auto points = [&edited] { return edited.scene() ? edited.scene()->sources.size() : 0u; };
    const bool twenty = added == std::size_t{1} && edited.instruments().size() == 2 && points() == 20;
    const bool heard_both = heard(edited, handpan::D_KURD[0]) > 0.0f;
    report.expect(admitted && twenty && heard_both && edited.can_undo(),
                  "a hand pan added to the player: twenty points in the scene, the note still heard, a step to undo");
    edited.undo();
    edited.wait_idle();
    const bool back = edited.instruments().size() == 1 && points() == 10 && heard(edited, handpan::D_KURD[0]) > 0.0f;
    edited.redo();
    edited.wait_idle();
    const bool again = edited.instruments().size() == 2 && points() == 20;
    const std::uint64_t staged = edited.graph().posted();
    Pose stepped = edited.setup().project.players[0].place;
    stepped.position.x += 0.5;
    edited.move_player(0, stepped);
    const bool walked = edited.graph().posted() == staged && edited.can_undo();
    edited.undo();
    report.expect(walked && edited.graph().posted() == staged &&
                      edited.setup().project.players[0].place.position.x == stepped.position.x - 0.5,
                  "a player walking with their stand: no one restaged (what their hands hold goes on), a step undone");
    edited.remove_instrument(1);
    edited.wait_idle();
    report.expect(back && again && edited.instruments().size() == 1 && points() == 10 &&
                      heard(edited, handpan::D_KURD[0]) > 0.0f,
                  "undone, redone, removed: the scene follows the stand, the hand pan left keeps playing");

    // a didgeridoo given to the hand pan's player, a card playing its blank part (the drone held)
    const std::optional<std::size_t> blown = edited.add_instrument(0, didgeridoo::DidgeridooBody{});
    edited.wait_idle();
    const bool twelve = blown == std::size_t{1} && points() == 12 &&
                        std::fabs(edited.setup().project.instruments[1].pose.position.z -
                                  StandInstaller::height(BodyPlace::seated_lips)) < 1e-9 &&
                        edited.setup().project.instruments[1].pose.pitch < 0.0;
    const float unplayed_drone = radiated(edited, keyboard(handpan::D_KURD[1]), 2)[1];
    const float pan_heard = heard(edited, handpan::D_KURD[0]);
    edited.set_parts(1, {didgeridoo::DidgeridooLanes::blank("Drone", {4, 4}, 1)});
    Conductor drone;
    Section held_card;
    held_card.variants = {{{Section::NO_PART, 0}}};
    drone.sections = {held_card};
    edited.set_conductor(drone);
    edited.transport().play();
    const float drone_heard = radiated(edited, keyboard(handpan::D_KURD[1]), 2)[1];
    edited.transport().stop();
    report.expect(twelve && pan_heard > 0.0f && edited.refused(0) == 0,
                  "a didgeridoo given to the hand pan's player: two more points, at the lips; a keyboard note still "
                  "the hand pan's, nothing refused");
    report.expect(unplayed_drone > 0.0f && unplayed_drone < 0.01f * drone_heard,
                  "no one blowing, the didgeridoo sings with the hand pan through the air, far below its drone once a "
                  "card plays its part (" + std::to_string(20.0 * std::log10(unplayed_drone / drone_heard)) + " dB)");

    // a machine that hears one hand pan of two: the one beyond kept in the project, unplayed; which is played chosen
    StudioSetup tight = two;
    tight.threads = 1;
    tight.scene_share = 0.12;
    tight.costs = test::simulated_machine(RATE, BLOCK, tight.threads, 1.0);
    StudioSession small(GRMS_SADIE2_DIR, tight);
    small.wait_idle();
    const std::size_t pan_points = HandPanSession::points(handpan::D_KURD.size());
    report.expect(small.capacity() >= pan_points && small.capacity() < 2 * pan_points && small.loaded(0) &&
                      !small.loaded(1) && small.load(pan_points) <= 1.0 && small.load(2 * pan_points) > 1.0 &&
                      !small.admit(0, catalogue::HAND_PAN, pan_points).admitted(),
                  "a machine that hears one hand pan: the second kept unplayed, its load above the machine's, no "
                  "room for a third");
    small.choose_loaded({false, true});
    small.wait_idle();
    const bool swapped = !small.loaded(0) && small.loaded(1) && small.left_out(0) &&
                         small.scene()->sources.size() == pan_points;
    small.add_player();
    small.undo();
    small.wait_idle();
    report.expect(swapped && !small.loaded(0) && small.left_out(0) && small.loaded(1),
                  "the second chosen, the first left out: never loaded again by itself as the stand changes");
    small.choose_loaded({true, true});
    report.expect(!small.loaded(0) && !small.left_out(0) && small.loaded(1),
                  "both chosen on a machine that hears one: the one beyond what it hears unplayed");
    const std::vector<int> retuned = test::pan(setup.project.instruments[0]).settings.notes;
    small.set_notes(1, retuned);
    small.wait_idle();
    const bool tuned = small.loaded(1) && test::pan(small.setup().project.instruments[1]).settings.notes == retuned;
    small.undo();
    report.expect(tuned && small.loaded(1) &&
                      test::pan(small.setup().project.instruments[1]).settings !=
                          test::pan(setup.project.instruments[0]).settings,
                  "a hand pan's notes changed, solved again and played; undone");
    return report.finish();
}
