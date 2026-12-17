// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The players and their stands in the studio's view (Anthony, 16/12/2026), on the first session opened without a
// sound card: a card per player (app/widgets/player_card.hpp), a player added, a hand pan added to them and picked in
// the panel, its scale stepped on its row, undone; a hand pan and a player taken away once the question is answered,
// never the last player. The panel (app/widgets/instrument_panel.hpp): the scale and a field's note stepped, the
// height raised only off the lap, and with the whole stand from the player's card. On a machine that hears one hand
// pan: the button that adds one disabled, the reason written; a project of two opened there, the dialog that chooses
// which it plays (app/widgets/load_chooser.hpp): the load of the boxes ticked, the button disabled above the machine,
// the instruments played as ticked. Every name that can be renamed: a pencil after it, a click on it renames. A button
// for each kind of the catalogue: a didgeridoo added to the hand pan's player, its row saying its bore, no stepper; a
// second one refused, the reason written (one mouth); on the machine that hears one hand pan, the didgeridoo still
// offered. Its roll (app/roll/didgeridoo_roll.hpp): composed from the room, its seven lanes across its part, its bars
// stepped from the roll's header.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/room/didgeridoo_figure.hpp"
#include "app/room/instrument_figures.hpp"
#include "app/roll/didgeridoo_roll.hpp"
#include "app/roll/lane_span.hpp"
#include "app/roll/roll_panel.hpp"
#include "app/widgets/conductor_panel.hpp"
#include "app/widgets/conductor_strip.hpp"
#include "app/widgets/didgeridoo_controls.hpp"
#include "app/widgets/section_card.hpp"
#include "app/widgets/instrument_panel.hpp"
#include "app/widgets/instrument_picture.hpp"
#include "app/widgets/name_label.hpp"
#include "support/mouse_events.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "app/widgets/music_text.hpp"
#include "constants/feel.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_profiles.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "constants/ui/load.hpp"
#include "constants/ui/studio_layout.hpp"
#include "kit/vector_math.hpp"
#include "support/simulated_machine.hpp"
#include "support/simulated_studio.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr float DRAGGED_PIXELS = 40.0f; // a drag of the didgeridoo in the room
constexpr float GRIP_PIXELS = 1.5f;     // the part grabbed this near the pointer after it

std::vector<int> scale(std::size_t s) { return handpan::SCALES[s].notes(); }
} // namespace

int main()
{
    test::TestReport report("stand_column");
    const juce::ScopedJuceInitialiser_GUI juce;
    ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    StudioSetup two_pans;
    {
        ui::StudioAudio audio(test::simulated_studio(RATE, BLOCK), false);
        audio.open_now(RATE, BLOCK);
        StudioSession& session = *audio.session();
        session.wait_idle();
        ui::StudioView view(audio);
        view.setSize(ui::layout::WINDOW_WIDTH, ui::layout::WINDOW_HEIGHT);
        view.refresh();
        ui::StandColumn& stand = view.stand();
        const auto& project = session.setup().project;

        const ui::PlayerCard::Shown& first = stand.card(0)->shown();
        report.expect(stand.card(1) == nullptr && first.name == "Player 1" && first.rows.size() == 1 &&
                          first.rows[0].name == "Hand pan 1" && stand.card(0)->scale(0).text() == "D Kurd" &&
                          first.rows[0].picked && !stand.card(0)->remove_button().isEnabled(),
                      "a card per player: their name, a row per instrument with its scale, the one picked; the last "
                      "player cannot be taken away");

        // every name that can be renamed shows a pencil right after it; a click on it renames
        for (ui::NameLabel* name : {&stand.card(0)->name(), &stand.card(0)->name(0)})
        {
            const juce::Rectangle<float> pencil = name->pencil();
            const float text = juce::GlyphArrangement::getStringWidth(name->getFont(), name->getText());
            report.expect(pencil.getX() > text && pencil.getRight() <= static_cast<float>(name->getWidth()),
                          "a pencil right after the name " + name->getText().toStdString());
        }
        ui::NameLabel& player_name = stand.card(0)->name();
        const juce::Point<float> on_pencil = player_name.pencil().getCentre();
        player_name.mouseUp(test::mouse(player_name, on_pencil, on_pencil, test::LEFT, false));
        const bool editing = player_name.isBeingEdited();
        if (auto* editor = player_name.getCurrentTextEditor())
            editor->setText("Anthony's drummer", false);
        player_name.hideEditor(false);
        report.expect(editing && project.players[0].name == "Anthony's drummer",
                      "a click on the pencil renames the player");
        view.undo();

        stand.add_player().onClick();
        ui::PlayerCard& second = *stand.card(1);
        second.add_button(0).onClick();
        session.wait_idle();
        report.expect(project.players.size() == 2 && project.instruments.size() == 2 &&
                          project.instruments[1].player == 1 && second.shown().rows.size() == 1 &&
                          stand.picked() == 1 && view.panel().picked() == 1,
                      "a player added, a hand pan added to them, picked in the panel");

        second.scale(0).on_step(1);
        session.wait_idle();
        const bool stepped = test::pan(project.instruments[1]).settings.notes == scale(1) &&
                             second.scale(0).text() == handpan::SCALES[1].name &&
                             view.panel().hand_pan()->scale().text() == handpan::SCALES[1].name;
        view.undo();
        report.expect(stepped && test::pan(project.instruments[1]).settings.notes == scale(0) &&
                          second.scale(0).text() == "D Kurd",
                      "the scale stepped on the instrument's row, shown there and in the panel; undone");
        two_pans = session.setup();

        second.remove_button(0).onClick();
        const bool asked = view.question() != nullptr && project.instruments.size() == 2;
        view.answer(0);
        session.wait_idle();
        report.expect(asked && project.instruments.size() == 1 && stand.card(1)->shown().rows.empty(),
                      "a hand pan taken away once the question is answered");
        stand.card(1)->remove_button().onClick();
        view.answer(1);
        const bool kept = project.players.size() == 2;
        stand.card(1)->remove_button().onClick();
        view.answer(0);
        report.expect(kept && project.players.size() == 1 && stand.card(1) == nullptr,
                      "a player kept when the question is cancelled, taken away when answered");

        // a didgeridoo beside the hand pan
        ui::PlayerCard& holder = *stand.card(0);
        const bool offered = holder.shown().offers.size() == 2 && holder.shown().offers[1].kind == "Didgeridoo" &&
                             holder.add_button(1).getButtonText() == "+  Didgeridoo";
        holder.add_button(1).onClick();
        session.wait_idle();
        const ui::PlayerCard::Row* blown = holder.shown().rows.size() == 2 ? &holder.shown().rows[1] : nullptr;
        report.expect(offered && project.instruments.size() == 2 &&
                          std::holds_alternative<didgeridoo::DidgeridooBody>(project.instruments[1].body) &&
                          blown != nullptr && blown->name == "Didgeridoo 1" && blown->scale == "1.50 m" &&
                          !blown->steps && !holder.scale(1).isVisible() && stand.picked() == 1,
                      "a didgeridoo added beside the hand pan: its row says its bore, nothing to step, picked");
        report.expect(!holder.add_button(1).isEnabled() &&
                          holder.shown().offers[1].refusal == "No limb left: a didgeridoo blows into it" &&
                          holder.wanted_height() == ui::PlayerCard::preferred_height(2, 1),
                      "a second didgeridoo refused, the reason written under the buttons: one mouth");

        // the didgeridoo met in the room: from the lips down to the floor, picked by a click on its bore, drawn alone
        // for the chooser's card
        ui::RoomView& room = view.room();
        view.refresh();
        stand.pick(0);
        const auto blown_figure = ui::InstrumentFigures::in_room(session, 1);
        const auto* tube = dynamic_cast<const ui::DidgeridooFigure*>(blown_figure.get());
        const ui::RoomCamera seen = room.camera();
        const auto on_bore = tube != nullptr ? seen.project(tube->middle()) : std::nullopt;
        if (on_bore)
        {
            room.mouseDown(test::mouse(room, *on_bore, *on_bore, test::LEFT, false));
            room.mouseUp(test::mouse(room, *on_bore, *on_bore, test::LEFT, false));
        }
        const Pose lips = project.instruments[1].pose;
        report.expect(tube != nullptr && on_bore && tube->under(*on_bore, seen) && room.picked() == 1 &&
                          stand.picked() == 1 && room.seen_at(1).has_value() &&
                          std::fabs(tube->open_end().z) < 1e-9 && tube->legs().empty() &&
                          std::fabs(VectorMath::length(VectorMath::subtract(tube->open_end(), lips.position)) - 1.5) <
                              1e-9,
                      "the didgeridoo in the room: its open end on the floor 1.50 m down its bore from the lips, no "
                      "stand under it, picked by a click on its bore");
        room.createComponentSnapshot(room.getLocalBounds()); // drawn, shadow and all

        // dragged by its bore, the part grabbed stays under the pointer (Anthony, 17/12/2026: as easy to move as a
        // hand pan), wherever along the bore and however high it stands; each drag undone
        const auto stays_under = [&](double share) {
            const auto figure = ui::InstrumentFigures::in_room(session, 1);
            const auto* bore = dynamic_cast<const ui::DidgeridooFigure*>(figure.get());
            if (bore == nullptr)
                return false;
            const Vector3 from = project.instruments[1].pose.position;
            const Vector3 grabbed =
                VectorMath::add(from, VectorMath::scale(VectorMath::subtract(bore->open_end(), from), share));
            const ui::RoomCamera eyes = room.camera();
            const auto pressed = eyes.project(grabbed);
            if (!pressed || !bore->under(*pressed, eyes))
                return false;
            const Vector3 player_before = project.players[0].place.position;
            const juce::Point<float> to = *pressed + juce::Point<float>(DRAGGED_PIXELS, 0.0f);
            room.mouseDown(test::mouse(room, *pressed, *pressed, test::LEFT, false));
            room.mouseDrag(test::mouse(room, to, *pressed, test::LEFT, true));
            room.mouseUp(test::mouse(room, to, *pressed, test::LEFT, true));
            const Vector3 moved = VectorMath::subtract(project.players[0].place.position, player_before);
            const auto now = room.camera().project(VectorMath::add(grabbed, moved));
            const bool under = VectorMath::length(moved) > 0.0 && now && now->getDistanceFrom(to) < GRIP_PIXELS;
            view.undo();
            view.refresh();
            return under;
        };
        report.expect(stays_under(0.25) && stays_under(0.75),
                      "seated: dragged by its bore near the lips or near its open end, the part grabbed stays under "
                      "the pointer");
        session.set_posture(0, Posture::standing);
        view.refresh();
        const auto upright_figure = ui::InstrumentFigures::in_room(session, 1);
        const auto* leaning = dynamic_cast<const ui::DidgeridooFigure*>(upright_figure.get());
        bool feet_down = leaning != nullptr && leaning->legs().size() == 2;
        if (leaning != nullptr)
            for (const auto& leg : leaning->legs())
                feet_down = feet_down && leg[1].z == 0.0 && leg[0].z > 0.0;
        report.expect(feet_down && leaning->open_end().z > 0.0,
                      "standing, its bore too short to reach the floor: its open end on the two legs of its stand");
        report.expect(stays_under(0.1) && stays_under(0.75),
                      "standing, its lips above the listener's eyes: dragged by its bore, the part grabbed stays under "
                      "the pointer");
        room.createComponentSnapshot(room.getLocalBounds());
        view.undo();
        ui::InstrumentPicture picture;
        picture.setSize(ui::load::PICTURE_WIDTH, ui::load::PICTURE_WIDTH);
        picture.show(ui::InstrumentFigures::alone(session, 1));
        const juce::Image drawn = picture.createComponentSnapshot(picture.getLocalBounds());
        const auto inked = [&](int from, int to) {
            int count = 0;
            for (int y = 0; y < drawn.getHeight(); ++y)
                for (int x = from; x < to; ++x)
                    count += drawn.getPixelAt(x, y).getAlpha() > 0 ? 1 : 0;
            return count;
        };
        const int half = drawn.getWidth() / 2;
        report.expect(inked(0, half / 2) > 0 && inked(drawn.getWidth() - half / 2, drawn.getWidth()) > 0,
                      "its picture: the bore across the card, from one side to the other");

        // its panel: its bore chosen in place, each step held on a worker, the interface never waiting
        ui::InstrumentPanel& bore_panel = view.panel();
        bore_panel.pick(1);
        ui::DidgeridooControls* bore = bore_panel.didgeridoo();
        const auto design = [&] { return std::get<didgeridoo::DidgeridooBody>(project.instruments[1].body).design; };
        // (read again each time: the session's instruments are replaced as a whole by each change)
        report.expect(bore != nullptr && bore_panel.hand_pan() == nullptr && bore->length().text() == "1.50 m" &&
                          bore->mouth().text() == "40 mm" && bore->end().text() == "90 mm" &&
                          bore->flare().text() == "1.00 m" && bore->wall().text() == "smooth" &&
                          !bore->tree().isEnabled(),
                      "the didgeridoo's panel: its length, its mouth and open end, where it flares, its wall");
        if (bore != nullptr)
        {
            const auto asked_at = std::chrono::steady_clock::now();
            bore->mouth().on_step(1);
            const double waited =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - asked_at).count();
            const bool waiting = bore->holding() && bore->mouth().text() == "42 mm" && design().mouth_diameter == 0.040;
            bore->wait_held();
            bore_panel.advance(1.0);
            didgeridoo::BoreDesign wider;
            wider.mouth_diameter = 0.042;
            report.expect(waiting && waited < 50.0 && !bore->holding() &&
                              design() == didgeridoo::BoreDesigner::held(wider) && bore->mouth().text() == "42 mm",
                          "a wider mouth: asked at once (" + std::to_string(waited) +
                              " ms), shown dimmed, held on the worker, then the bore changed");
            bore->length().on_step(2);
            bore->wait_held();
            bore_panel.advance(2.0);
            const bool longer = std::fabs(design().length - 1.6) < 1e-9 && bore->length().text() == "1.60 m";
            view.undo();
            report.expect(longer && std::fabs(design().length - 1.5) < 1e-9 && view.undo() &&
                              design().mouth_diameter == 0.040,
                          "its length two steps longer, held at once; each change one step undone");
            bore_panel.refresh();
            bore->wall().on_step(1);
            const auto gnawed = [&] { return std::get<didgeridoo::DidgeridooBody>(project.instruments[1].body); };
            const bool eaten = gnawed().wall == didgeridoo::BoreWall::termite &&
                               bore->wall().text() == "termite-eaten" && bore->tree().isEnabled();
            bore->tree().on_step(1);
            report.expect(eaten && gnawed().tree == 1 && bore->tree().text() == "1",
                          "its wall termite-eaten, at once; then another tree");
        }
        // its roll: composed from the room, a part made for the card, its seven lanes across the whole part; its bars
        // stepped from the roll's header, the lanes lengthened, the roll reading the part again; undone
        const auto blown_parts = [&] {
            return std::get<didgeridoo::DidgeridooBody>(project.instruments[1].body).parts;
        };
        // a card's arrows on a didgeridoo with no part yet: a blank part made and played there, one step
        ui::SectionCard* first_card = view.conductor().strip().card(0);
        const bool partless = blown_parts().empty() &&
                              session.setup().project.conductor.sections[0].part_of(1, 0) == Section::NO_PART;
        if (first_card != nullptr)
            first_card->on_part(1, 1);
        const bool given =
            blown_parts().size() == 1 && session.setup().project.conductor.sections[0].part_of(1, 0) == 0;
        // its row names the part it plays, not "rest" (a didgeridoo's part has no hand pan pattern to draw)
        const bool named = first_card != nullptr && first_card->part_text(1) != "rest";
        // and draws its lanes small: violet pixels (the didgeridoo's tint) on a card that had none before
        bool lanes_drawn = false;
        if (first_card != nullptr)
        {
            const juce::Image card = first_card->createComponentSnapshot(first_card->getLocalBounds());
            for (int y = 0; y < card.getHeight() && !lanes_drawn; ++y)
                for (int x = 0; x < card.getWidth() && !lanes_drawn; ++x)
                {
                    const juce::Colour c = card.getPixelAt(x, y);
                    lanes_drawn = c.getRed() > c.getGreen() + 40 && c.getBlue() > c.getGreen() + 40;
                }
        }
        view.undo();
        report.expect(partless && given && named && lanes_drawn && blown_parts().empty(),
                      "a card's arrow on an instrument with no part: a blank part made, played by the card; undone");
        view.open_instrument(1);
        ui::RollPanel& rolls = view.roll_panel();
        ui::DidgeridooRoll* lanes = rolls.didgeridoo_roll();
        const auto knots_of = [](const didgeridoo::DidgeridooPart& part) {
            return static_cast<std::size_t>(didgeridoo::DidgeridooLanes::beats(part.signature, part.bars) *
                                            feel::KNOTS_PER_BEAT);
        };
        const bool composed = lanes != nullptr && rolls.hand_pan_roll() == nullptr && rolls.instrument() == 1 &&
                              blown_parts().size() == 1 && lanes->shown() && *lanes->shown() == blown_parts()[0] &&
                              lanes->shown()->lanes.knots.size() == didgeridoo::DidgeridooLanes::COUNT &&
                              lanes->shown()->lanes.knots[0].size() == knots_of(blown_parts()[0]) &&
                              !rolls.toolbar().offered(ui::RollToolbar::copy) &&
                              rolls.toolbar().offered(ui::RollToolbar::undo);
        report.expect(composed, "the didgeridoo composed from the room: its part made for the card, its seven lanes "
                                "across the part, no command on a stretch yet");
        if (lanes != nullptr)
        {
            const int bars = blown_parts()[0].bars;
            rolls.header().bars().on_step(1);
            lanes->advance(0.0);
            const didgeridoo::DidgeridooPart longer = blown_parts()[0];
            const bool lengthened = longer.bars == bars + 1 && longer.lanes.knots[0].size() == knots_of(longer) &&
                                    didgeridoo::DidgeridooLanes::fits(longer) && *lanes->shown() == longer &&
                                    rolls.header().bars().text() == ui::MusicText::bars(bars + 1);
            view.undo();
            lanes->advance(0.0);
            report.expect(lengthened && blown_parts()[0].bars == bars && lanes->shown()->bars == bars,
                          "its bars stepped from the roll's header: the lanes lengthened, read again; undone");

            // a stretch chosen on the ruler (a click: its bar; a drag: whole beats), a profile written on it in one
            // step, undone; Escape forgets the stretch before leaving
            const ui::LanePainter ruled = lanes->painter();
            const float ruler_y = ruled.ruler().getCentreY();
            const auto at = [&](double beat) { return juce::Point<float>(ruled.x_of(beat), ruler_y); };
            const bool none = lanes->chosen().empty() && lanes->profiles(0).offered(); // offered on the whole part
            lanes->mouseDown(test::mouse(*lanes, at(2.5), at(2.5), test::LEFT, false)); // in its one bar of 4/4
            lanes->mouseUp(test::mouse(*lanes, at(2.5), at(2.5), test::LEFT, false));
            const bool clicked = lanes->chosen() == ui::KnotSpan{0, 4 * feel::KNOTS_PER_BEAT} &&
                                 lanes->profiles(didgeridoo::DidgeridooLanes::nose).offered();
            lanes->mouseDown(test::mouse(*lanes, at(2.6), at(2.6), test::LEFT, false));
            lanes->mouseDrag(test::mouse(*lanes, at(0.3), at(2.6), test::LEFT, true));
            lanes->mouseUp(test::mouse(*lanes, at(0.3), at(2.6), test::LEFT, true));
            const bool dragged = lanes->chosen() == ui::KnotSpan{0, 3 * feel::KNOTS_PER_BEAT};
            // on two bars: a click in the second, its bar; in 6/8, eighth notes (half a quarter)
            const std::size_t k = feel::KNOTS_PER_BEAT;
            const bool snapped = ui::LaneSpan::bar(4.5, {4, 4}, 8.0) == ui::KnotSpan{4 * k, 4 * k} &&
                                 ui::LaneSpan::between(2.2, 0.7, {6, 8}, 6.0) == ui::KnotSpan{k / 2, 2 * k} &&
                                 ui::LaneSpan::between(7.9, 9.0, {4, 4}, 8.0) == ui::KnotSpan{7 * k, k};
            report.expect(none && clicked && dragged && snapped,
                          "a stretch chosen on the ruler: a click its bar, a drag whole beats either way; the "
                          "profiles offered with or without");

            // each profile filed beside the lane of its first recipe: the accents beside the breath, a dingo's howl
            // beside the voice
            const auto& profiles = didgeridoo::DidgeridooProfiles::all();
            const auto filed_at = [&](std::size_t lane, const std::string& name) -> std::optional<std::size_t> {
                const auto& beside = lanes->filed(lane);
                for (std::size_t i = 0; i < beside.size(); ++i)
                    if (profiles[beside[i]].name == name)
                        return i;
                return std::nullopt;
            };
            const auto toot = didgeridoo::DidgeridooLanes::toot;
            const auto train = filed_at(toot, "Toot train");
            const auto voice = didgeridoo::DidgeridooLanes::voice;
            const auto howl = filed_at(voice, "Dingo howl");
            const bool drawn_howl = howl && lanes->profiles(voice).chip(*howl).written().size() == 4 &&
                                    lanes->profiles(voice).chip(*howl).written().front() == voice &&
                                    lanes->profiles(voice).chip(*howl).getTooltip() == "Dingo howl";
            report.expect(train && filed_at(didgeridoo::DidgeridooLanes::breath, "Triplets") && drawn_howl &&
                              filed_at(didgeridoo::DidgeridooLanes::vowel, "Triplet groove") &&
                              lanes->profiles(toot).getRight() == lanes->getWidth() &&
                              lanes->profiles(toot).getBounds().getCentreY() ==
                                  lanes->painter().lane(toot).toNearestInt().getCentreY(),
                          "each profile filed beside the lane of its first recipe, at the lane's height, drawn as the "
                          "curves it writes (its own lane first), named in its tooltip");
            if (train)
                lanes->profiles(toot).chip(*train).onClick();
            const didgeridoo::DidgeridooPart tooted = blown_parts()[0];
            const bool written = tooted.lanes.zones.size() == 1 && tooted.lanes.zones[0].recipe.lane == toot &&
                                 tooted.lanes.zones[0].first == 0 &&
                                 tooted.lanes.zones[0].end() == 3 * feel::KNOTS_PER_BEAT && *lanes->shown() == tooted;
            // its lane's Reset: the toots gone from the stretch, the lane at rest, one step too
            lanes->profiles(toot).reset().onClick();
            const didgeridoo::DidgeridooPart rested = blown_parts()[0];
            const double neutral = didgeridoo::DidgeridooLanes::specs()[toot].neutral;
            const bool reset = rested.lanes.zones.empty() &&
                               std::all_of(rested.lanes.knots[toot].begin(), rested.lanes.knots[toot].end(),
                                           [&](double v) { return v == neutral; });
            view.undo();
            const bool back = blown_parts()[0] == tooted;
            view.undo();
            lanes->advance(0.0);
            report.expect(written && reset && back && blown_parts()[0].lanes.zones.empty() &&
                              lanes->shown()->lanes.zones.empty() &&
                              lanes->chosen() == ui::KnotSpan{0, 3 * feel::KNOTS_PER_BEAT},
                          "a profile written on the stretch from beside its lane, the lane reset there, each one "
                          "step undone; the stretch kept");
            const auto leave = lanes->on_leave;
            bool left = false;
            lanes->on_leave = [&] { left = true; };
            lanes->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            const bool forgot = lanes->chosen().empty() && !left;
            lanes->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            lanes->on_leave = leave;
            report.expect(forgot && left, "Escape forgets the stretch first, then leaves");
            // with no stretch chosen a profile and a Reset act on the whole part (Anthony, 17/12/2026)
            if (train)
                lanes->profiles(toot).chip(*train).onClick();
            const didgeridoo::DidgeridooPart whole = blown_parts()[0];
            const bool all = whole.lanes.zones.size() == 1 && whole.lanes.zones[0].first == 0 &&
                             whole.lanes.zones[0].end() == whole.lanes.knots[toot].size();
            lanes->profiles(toot).reset().onClick();
            const bool whole_reset = blown_parts()[0].lanes.zones.empty();
            view.undo();
            view.undo();
            report.expect(all && whole_reset && blown_parts()[0].lanes.zones.empty(),
                          "no stretch chosen: a profile written on the whole part, the lane reset on all of it");
        }
        rolls.leave();
        session.remove_instrument(1);
        session.wait_idle();

        // the panel, on the first hand pan
        ui::InstrumentPanel& panel = view.panel();
        stand.pick(0);
        panel.hand_pan()->scale().on_step(-1);
        session.wait_idle();
        const bool panel_scale = test::pan(project.instruments[0]).settings.notes == scale(handpan::SCALES.size() - 1);
        panel.hand_pan()->scale().on_step(1);
        const int ding = test::pan(project.instruments[0]).settings.notes[0];
        panel.hand_pan()->note(0).on_step(1);
        session.wait_idle();
        report.expect(panel_scale && test::pan(project.instruments[0]).settings.notes[0] == ding + 1 &&
                          panel.hand_pan()->note(0).text() != "D3",
                      "the panel: the scale stepped (round the list), the ding a semitone up");
        const double lap = project.instruments[0].pose.position.z;
        panel.hand_pan()->height().on_step(1);
        const bool on_lap = project.instruments[0].pose.position.z == lap;
        stand.card(0)->posture().on_step(1);
        const double standing = project.instruments[0].pose.position.z;
        panel.hand_pan()->height().on_step(1);
        report.expect(on_lap && project.players[0].posture == Posture::standing &&
                          project.instruments[0].pose.position.z > standing,
                      "the height: kept on the lap, raised on the stand once standing");
        const double before_stand = project.instruments[0].pose.position.z;
        ui::ChoiceStepper& stand_height = stand.card(0)->stand();
        const bool shown_stand = stand_height.isVisible() && stand_height.text().startsWith("stand");
        stand.card(0)->stand().on_step(1);
        report.expect(shown_stand && project.instruments[0].pose.position.z > before_stand,
                      "the whole stand raised a step from the player's card");
    }
    {
        // a machine that hears one hand pan
        StudioSetup tight = ui::StudioApplication::first_setup();
        tight.threads = 1;
        tight.scene_share = 0.12;
        tight.costs = test::simulated_machine(RATE, BLOCK, tight.threads, 1.0);
        ui::StudioAudio audio(tight, false);
        audio.open_now(RATE, BLOCK);
        audio.session()->wait_idle();
        ui::StudioView view(audio);
        view.setSize(ui::layout::WINDOW_WIDTH, ui::layout::WINDOW_HEIGHT);
        view.session_opened();
        const ui::PlayerCard& card = *view.stand().card(0);
        report.expect(view.load_chooser() == nullptr && !view.stand().card(0)->add_button(0).isEnabled() &&
                          card.shown().offers[0].refusal.startsWith("No room for a hand pan") &&
                          card.wanted_height() == ui::PlayerCard::preferred_height(1, 1) &&
                          view.stand().card(0)->add_button(1).isEnabled(),
                      "no room for another hand pan: its button disabled, the reason written under it; a "
                      "didgeridoo's two points still offered (" + card.shown().offers[0].refusal.toStdString() + ")");
    }
    {
        // the project of two hand pans opened on it
        two_pans.threads = 1;
        two_pans.scene_share = 0.12;
        two_pans.costs = test::simulated_machine(RATE, BLOCK, two_pans.threads, 1.0);
        ui::StudioAudio audio(two_pans, false);
        audio.open_now(RATE, BLOCK);
        StudioSession& session = *audio.session();
        session.wait_idle();
        ui::StudioView view(audio);
        view.setSize(ui::layout::WINDOW_WIDTH, ui::layout::WINDOW_HEIGHT);
        view.session_opened();
        ui::LoadChooser* chooser = view.load_chooser();
        report.expect(chooser != nullptr && session.loaded(0) && !session.loaded(1) &&
                          chooser->card(0).played().getToggleState() && !chooser->card(1).played().getToggleState() &&
                          chooser->bar().shown() <= 1.0 && chooser->play().isEnabled(),
                      "a project the machine cannot play whole: the dialog, the instruments played ticked, within "
                      "the machine");
        if (chooser != nullptr)
        {
            chooser->card(1).played().setToggleState(true, juce::sendNotificationSync);
            const bool over = chooser->bar().shown() > 1.0 && !chooser->play().isEnabled();
            chooser->card(0).played().setToggleState(false, juce::sendNotificationSync);
            const bool within = chooser->bar().shown() <= 1.0 && chooser->play().isEnabled();
            chooser->play().onClick();
            session.wait_idle();
            report.expect(over && within && !session.loaded(0) && session.left_out(0) && session.loaded(1),
                          "both ticked: above the machine, the button disabled; the second alone: played, the first "
                          "left out");
        }
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return report.finish();
}
