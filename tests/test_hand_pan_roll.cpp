// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan roll (app/roll/hand_pan_roll.hpp) on the first session (a D Kurd), opened without a sound card at
// 48 kHz, blocks of 128, its part of one bar of 4/4 composed by mouse and keyboard as GRM Hand Pan v0.2.3's tests
// drive its SequencerView: a click puts a hit (into the session's part at once), a drag up draws it loud, its rim
// dragged down makes it softer, its body dragged moves it (onto 'D' near the middle), Ctrl + click adds to the
// selection, Ctrl + drag moves the selection, a rectangle selects, a step takes two hands at most, Ctrl + A then
// Delete empties the bar (one step of the studio's history, undone and redone), hits copied then pasted on the same steps of the next bar, a
// double-click removes, a bar selected from the gutter, Clear; a hit in a field's middle lands on 'D'. The wheel: a bar a swipe,
// never past the part. The hands are the player's: a side by its hand, a hit forced too soon refused (and shown so);
// a hit drawn while still is heard; a hit glows when its step plays. Under the part, what the others play: a note the
// D Kurd does not have in a gap of its own, drawn with the others (a pitch it has, none at all), gone with them.
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/roll/hand_pan_roll.hpp"
#include "app/studio_application.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/listening.hpp"
#include "models/section.hpp"
#include "support/mouse_events.hpp"
#include "support/simulated_studio.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::PatternHit;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr double FRAME = 1.0 / 60.0;

using test::COMMAND;
using test::LEFT;
using test::mouse;

void click(ui::HandPanRoll& roll, juce::Point<float> at, juce::ModifierKeys mods = LEFT)
{
    roll.mouseDown(mouse(roll, at, at, mods, false));
    roll.mouseUp(mouse(roll, at, at, mods, false));
}

void drag(ui::HandPanRoll& roll, juce::Point<float> from, juce::Point<float> to, juce::ModifierKeys mods = LEFT)
{
    roll.mouseDown(mouse(roll, from, from, mods, false));
    roll.mouseDrag(mouse(roll, to, from, mods, true));
    roll.mouseUp(mouse(roll, to, from, mods, true));
}

// the frames of the display, as many as `seconds` hold, the session's blocks played between them
struct Clock
{
    ui::StudioAudio& audio;
    ui::HandPanRoll& roll;
    double now = 0.0;
    float loudest = 0.0f;

    void run(double seconds)
    {
        std::array<float, BLOCK> left{}, right{};
        std::array<float*, 2> outputs{left.data(), right.data()};
        double played = now;
        for (const double end = now + seconds; now < end; now += FRAME)
        {
            for (; played < now; played += BLOCK / RATE)
            {
                audio.process(outputs.data(), 2, BLOCK);
                loudest = std::max(loudest, audio.session()->radiated(0));
            }
            roll.advance(now);
        }
    }
};
} // namespace

int main()
{
    test::TestReport report("hand_pan_roll");
    const juce::ScopedJuceInitialiser_GUI juce;
    ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    {
        ui::StudioAudio audio(test::simulated_studio(RATE, BLOCK), false);
        audio.open_now(RATE, BLOCK);
        StudioSession& session = *audio.session();
        session.wait_idle();
        session.set_parts(0, {{"Groove", handpan::PatternEditor::blank({4, 4}, 1)}});
        ui::HandPanRoll roll(audio);
        roll.setSize(900, 640);
        int changes = 0;
        roll.on_changed = [&] { ++changes; };
        roll.show(0, 0);
        Clock clock{audio, roll};
        const auto pattern = [&]() -> const handpan::Pattern& {
            return test::pan(session.setup().project.instruments[0]).parts[0].pattern;
        };
        const auto hits = [&]() -> const std::vector<PatternHit>& { return pattern().hits; };

        click(roll, roll.field_point(0, 5));
        report.expect(hits().size() == 1 && hits()[0].step == 0 && hits()[0].field == 5 &&
                          roll.selection() == std::vector<int>{0} && changes == 1,
                      "a click on a field: a hit there, in the session's part, selected, told");
        clock.run(0.5);
        report.expect(clock.loudest > 0.0f, "a hit drawn while the transport is still: heard");

        drag(roll, roll.field_point(2, 4), roll.field_point(2, 4) - juce::Point<float>(0.0f, 80.0f));
        report.expect(hits().size() == 2 && hits()[1].size > 0.9, "a hit drawn with a drag up: loud");
        const double before = hits()[0].size;
        const juce::Point<float> rim = roll.hit_rim_point(0);
        drag(roll, rim, rim + juce::Point<float>(0.0f, 40.0f));
        report.expect(hits()[0].size < before && hits().size() == 2 && hits()[0].step == 0,
                      "a hit taken by its rim, dragged down: softer, still in place");

        const PatternHit kept = hits()[0];
        drag(roll, roll.hit_point(0), roll.field_point(1, 5));
        report.expect(hits()[0].step == 1 && hits()[0].field == 5 && hits()[0].size == kept.size &&
                          std::fabs(hits()[0].x) < 1e-12 && std::fabs(hits()[0].y) < 1e-12,
                      "a hit taken by its body, dragged: moved a step, its loudness kept, onto 'D'");
        drag(roll, roll.hit_point(0), roll.field_point(0, 5));

        click(roll, roll.hit_point(1), COMMAND);
        report.expect(roll.selection().size() == 2, "Ctrl + click on a hit: added to the selection");
        drag(roll, roll.hit_point(1), roll.field_point(6, 4), COMMAND);
        report.expect(hits()[0].step == 4 && hits()[1].step == 6 && hits()[0].field == 5,
                      "Ctrl + drag: the selection moved four steps later, each on its field");

        roll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
        drag(roll, roll.field_point(15, 0) + juce::Point<float>(-400.0f, -10.0f),
             roll.field_point(5, 0) + juce::Point<float>(400.0f, 30.0f), COMMAND);
        report.expect(roll.selection() == std::vector<int>{1}, "Ctrl + drag elsewhere: a rectangle selects what it covers");

        click(roll, roll.field_point(6, 2));
        click(roll, roll.field_point(6, 7));
        report.expect(hits().size() == 3 && handpan::PatternEditor::hits_at(pattern(), 6) == 2,
                      "a third hit at a step: refused (two hands)");

        roll.keyPressed(juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0));
        roll.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        report.expect(hits().empty(), "Ctrl + A, Delete: the bar emptied");
        const bool studio_s = !roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
        report.expect(studio_s && session.undo() && hits().size() == 3,
                      "Ctrl + Z left to the studio, whose history has the bar emptied as one step: back");
        report.expect(session.redo() && hits().empty(), "redone: emptied again");
        session.undo();

        std::vector<handpan::HandPanPart> parts = test::pan(session.setup().project.instruments[0]).parts;
        handpan::PatternEditor::set_bars(parts[0].pattern, 2);
        session.set_parts(0, parts);
        clock.run(FRAME);
        roll.select_all();
        roll.copy();
        roll.scroll_bars(1);
        clock.run(1.0);
        report.expect(roll.bottom_step() == 16.0, "the roll glides to the next bar and stops on its line");
        roll.paste();
        std::vector<int> first, second;
        for (const PatternHit& h : hits())
            (h.step < 16 ? first : second).push_back(h.step % 16);
        std::sort(first.begin(), first.end());
        std::sort(second.begin(), second.end());
        report.expect(hits().size() == 6 && roll.selection().size() == 3 && first == second,
                      "Select all, Copy, the next bar on screen, Paste: the hits on the same steps of that bar");
        roll.mouseDoubleClick(mouse(roll, roll.hit_point(5), roll.hit_point(5), LEFT, false, 2));
        report.expect(hits().size() == 5, "a double-click on a hit: removed");
        roll.scroll_bars(-1);
        clock.run(1.0);
        click(roll, roll.gutter_point(4));
        report.expect(roll.selection().size() == 3, "a click on the gutter of the bars' numbers: the bar's hits selected");
        roll.clear();
        report.expect(hits().size() == 2, "Clear with a bar selected: that bar");
        roll.clear();
        report.expect(hits().empty(), "Clear with nothing selected: the whole part");

        click(roll, roll.field_point(3, 4));
        report.expect(std::fabs(hits().back().x) < 1e-12 && std::fabs(hits().back().y) < 1e-12,
                      "a hit put in a field's middle: on 'D'");
        roll.clear();

        roll.scroll_bars(1);
        report.expect(roll.target_step() == 16.0, "up a bar");
        roll.scroll_bars(10);
        report.expect(roll.target_step() == 16.0, "never past the part's last bar");
        roll.scroll_bars(-5);
        report.expect(roll.target_step() == 0.0, "never under the first bar");
        clock.run(1.0);

        // the hands are the player's: the lowest field on the right (struck by the right hand), the next on the left
        click(roll, roll.field_point(0, 1));
        click(roll, roll.field_point(4, 2));
        clock.run(FRAME);
        report.expect(roll.hands().size() == 2 && roll.hands()[0] == Hand::right && roll.hands()[1] == Hand::left,
                      "each hit drawn in the hand its player strikes it with");
        parts = test::pan(session.setup().project.instruments[0]).parts;
        parts[0].pattern.hits = {{0, 1, 0.0, 0.0, 0.5, HandChoice::right}, {1, 1, 0.0, 0.0, 0.5, HandChoice::right}};
        session.set_parts(0, parts);
        session.set_tempo(240.0);
        clock.run(FRAME);
        report.expect(roll.hands().size() == 2 && roll.hands()[0] == Hand::right && !roll.hands()[1],
                      "a hit forced on a hand that cannot reach it in time: refused, shown so");

        session.set_tempo(90.0);
        Conductor piece; // a card playing the part, listened to
        Section card;
        card.variants = {{{0}}};
        piece.sections = {card};
        session.set_conductor(piece);
        session.listen({0, Listening::TUTTI});
        session.transport().play();
        clock.run(0.1);
        report.expect(roll.glow(0) > 0.0f, "a hit glows when its step plays");
        session.transport().stop();
        clock.run(3.0);
        const float fading = roll.glow(0);
        clock.run(2.0); // out under 1 % after GLOW_SECONDS ln(100) = 4.1 s
        report.expect(fading > 0.0f && fading < 0.1f && roll.glow(0) == 0.0f, "then fades, and goes out");

        // the others: C#4 (not on a D Kurd) in a gap, A3 on its field, a stroke with no pitch; drawn, then gone
        const juce::Point<float> ding = roll.field_point(0, 0);
        roll.set_ghosts(
            {{1, 1, 0.0, 0.0, 0.8, 61.0}, {1, 1, 1.0, 0.5, 0.5, 57.0}, {2, 1, 2.0, 0.0, 0.6, std::nullopt}});
        const bool gapped = roll.gaps().size() == 1 && roll.ghosts().size() == 3 && roll.field_point(0, 0) == ding;
        roll.createComponentSnapshot(roll.getLocalBounds()); // drawn, gaps, notes and strokes
        roll.set_ghosts({});
        report.expect(gapped && roll.gaps().empty(),
                      "the others under the part: a note the hand pan lacks in a gap of its own, the ding in its "
                      "middle; gone with them");
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return report.finish();
}
