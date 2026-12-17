// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One history and the usual edits across the whole studio (Anthony, 16/12/2026), in the studio's view on the first
// session opened without a sound card: the card selected duplicated (Ctrl+D, the same part), cloned (Ctrl+Shift+D,
// its own copy), copied and pasted (Ctrl+C, Ctrl+V), removed (Delete), each one step; undone in turn and redone. Then
// composing in the roll: a hit drawn and a hit dragged, each one step however many places it went through; the
// roll's Ctrl+Z left to the studio; the roll's Undo button and the studio's undo the same history, the cards' steps
// and the roll's alike, the roll showing what is undone.
#include <array>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/ui/studio_layout.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/composition.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "support/mouse_events.hpp"
#include "support/simulated_studio.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr double FRAME = 1.0 / 60.0;

using test::LEFT;
using test::mouse;

const juce::KeyPress CTRL(char c) { return juce::KeyPress(c, juce::ModifierKeys::commandModifier, 0); }
} // namespace

int main()
{
    test::TestReport report("studio_edits");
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

        Composition start = session.composition();
        test::pan(start.instruments[0]).parts = {{"Groove", handpan::PatternEditor::blank({4, 4}, 1)}};
        start.conductor.sections[0].variants = {{{0}}};
        session.set_composition(start);
        Conductor chosen = session.setup().project.conductor;
        ConductorEditor::select(chosen, 0, 0);
        session.set_conductor(chosen);
        view.refresh();
        const auto cards = [&] { return session.setup().project.conductor.sections.size(); };
        const auto parts = [&] { return test::pan(session.setup().project.instruments[0]).parts.size(); };
        const auto card_part = [&](std::size_t card) {
            return session.setup().project.conductor.sections[card].part_of(0);
        };

        view.keyPressed(CTRL('d'));
        report.expect(cards() == 2 && card_part(1) == 0 && parts() == 1, "Ctrl+D: the card duplicated, the same part");
        view.keyPressed(juce::KeyPress('d', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0));
        report.expect(cards() == 3 && card_part(2) == 1 && parts() == 2 &&
                          test::pan(session.setup().project.instruments[0]).parts[1].name == "Groove 2",
                      "Ctrl+Shift+D: the card cloned, its own copy of the part");
        view.keyPressed(CTRL('c'));
        view.keyPressed(CTRL('v'));
        report.expect(cards() == 4 && card_part(3) == 1, "Ctrl+C, Ctrl+V: the card pasted after it");
        view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        const bool asked = view.question() != nullptr && cards() == 4;
        view.answer(1);
        const bool kept = view.question() == nullptr && cards() == 4;
        view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        view.answer(0);
        report.expect(asked && kept && cards() == 3,
                      "Delete: asked first; cancelled, the card kept; answered, the card selected removed");

        const bool undone = view.undo() && cards() == 4 && view.undo() && cards() == 3 && view.undo() &&
                            cards() == 2 && parts() == 1 && view.undo() && cards() == 1;
        report.expect(undone, "each one step, undone in turn (the clone's part with it)");
        report.expect(view.redo() && view.redo() && cards() == 3 && parts() == 2, "redone");

        view.compose(0, 0);
        ui::HandPanRoll& roll = *view.roll_panel().hand_pan_roll();
        const auto hits = [&] { return test::pan(session.setup().project.instruments[0]).parts[0].pattern.hits; };
        const auto press = [&](juce::Point<float> from, juce::Point<float> to) {
            roll.mouseDown(mouse(roll, from, from, LEFT, false));
            if (to != from)
                for (int i = 1; i <= 4; ++i) // dragged through several places
                    roll.mouseDrag(mouse(roll, from + (to - from) * (static_cast<float>(i) / 4.0f), from, LEFT, true));
            roll.mouseUp(mouse(roll, to, from, LEFT, to != from));
        };
        press(roll.field_point(0, 5), roll.field_point(0, 5));
        press(roll.hit_point(0), roll.field_point(4, 5));
        report.expect(hits().size() == 1 && hits()[0].step == 4, "a hit drawn, then dragged four steps later");

        report.expect(!roll.keyPressed(CTRL('z')), "the roll's Ctrl+Z left to the studio");
        view.roll_panel().on_history(false); // the roll's Undo button
        roll.advance(FRAME);
        report.expect(hits().size() == 1 && hits()[0].step == 0, "the drag undone as one step");
        view.undo();
        roll.advance(2 * FRAME);
        report.expect(hits().empty() && roll.part() == 0, "the hit drawn undone, the roll showing it");
        report.expect(view.undo() && cards() == 2 && view.redo() && view.redo() && hits().size() == 1,
                      "the cards' steps and the roll's in one history");
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return report.finish();
}
