// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the instruments of the room show of the notes played (app/room/touch_marks.hpp): a strike shows from the
// moment it was played, ages with the frames and goes once it has shown its time, one told too late is passed over; a
// refused gesture shows; a laid finger stays until its note lifts, slides where its hand moves it, one per hand.
#include <optional>

#include "app/room/touch_marks.hpp"
#include "constants/ui/room_view.hpp"
#include "models/played_touch.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::ui;

int main()
{
    test::TestReport report("touch_marks");
    constexpr double SHOWN = room_view::STRIKE_SECONDS;
    TouchMarks marks;

    marks.take({1, 0, 62, TouchKind::strike, 100, {0.2, -0.1}, Hand::left}, 0.01);
    report.expect(marks.strikes().size() == 1 && marks.strikes()[0].instrument == 1 &&
                      marks.strikes()[0].note == 62 && marks.strikes()[0].velocity == 100 &&
                      marks.strikes()[0].hand == Hand::left && marks.strikes()[0].point == TouchPoint{0.2, -0.1} &&
                      marks.strikes()[0].age == 0.01 && !marks.strikes()[0].refused,
                  "a strike shows: where, how hard, by which hand, as old as it was told");
    marks.advance(SHOWN / 2.0);
    report.expect(marks.strikes().size() == 1 && marks.strikes()[0].age == 0.01 + SHOWN / 2.0,
                  "it ages with the frames");
    marks.advance(SHOWN / 2.0);
    report.expect(marks.strikes().empty(), "and goes once it has shown its time");

    marks.take({0, 0, 57, TouchKind::strike, 80, {}, Hand::right}, SHOWN);
    report.expect(marks.strikes().empty(), "a strike told too late to show is passed over");

    marks.take({0, 0, 60, TouchKind::strike, 90, {}, std::nullopt, 0.0, true}, 0.0);
    report.expect(marks.strikes().size() == 1 && marks.strikes()[0].refused && !marks.strikes()[0].hand,
                  "a gesture refused shows, with no hand");
    marks.advance(SHOWN);

    marks.take({0, 0, 64, TouchKind::rest, 0, {0.3, 0.0}, Hand::right, 4.0}, SHOWN * 4.0);
    report.expect(marks.fingers().size() == 1 && marks.fingers()[0].point == TouchPoint{0.3, 0.0} &&
                      marks.fingers()[0].force == 4.0 && marks.fingers()[0].hand == Hand::right,
                  "a laid finger shows, however late it was told");
    marks.take({0, 0, 64, TouchKind::rest, 0, {0.1, 0.0}, Hand::right, 9.0}, 0.0);
    report.expect(marks.fingers().size() == 1 && marks.fingers()[0].point == TouchPoint{0.1, 0.0} &&
                      marks.fingers()[0].force == 9.0,
                  "it slides and presses where its hand moves it");
    marks.take({0, 0, 64, TouchKind::rest, 0, {-0.4, 0.0}, Hand::left, 2.0}, 0.0);
    marks.take({1, 0, 64, TouchKind::rest, 0, {}, Hand::left, 2.0}, 0.0);
    report.expect(marks.fingers().size() == 3, "a finger of each hand, on each instrument");
    marks.advance(SHOWN * 10.0);
    report.expect(marks.fingers().size() == 3, "fingers stay as long as they lie");
    marks.take({0, 0, 64, TouchKind::lift}, 0.0);
    report.expect(marks.fingers().size() == 1 && marks.fingers()[0].instrument == 1,
                  "the note lifted: its fingers gone, the other instrument's kept");

    marks.take({0, 0, 62, TouchKind::strike, 100, {}, Hand::left}, 0.0);
    marks.clear();
    report.expect(marks.strikes().empty() && marks.fingers().empty(), "cleared: nothing shown");
    return report.finish();
}
