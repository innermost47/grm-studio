// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the others fall on the hand pan roll (app/roll/ghost_layout.hpp; Anthony, 16/12/2026), on a D Kurd: a note it
// has on its field's column; one it lacks in a gap of its own, at the column a hand pan with that note would give it,
// once however often it plays, after the fields, the ding kept in the middle; none for a note without a pitch; a card
// longer than the part folded onto it.
#include <optional>
#include <vector>

#include "app/roll/ghost_layout.hpp"
#include "app/roll/roll_layout.hpp"
#include "models/ghost_note.hpp"
#include "models/hand.hpp"
#include "support/test_report.hpp"

using namespace grms;
using ui::GhostLayout;

int main()
{
    test::TestReport report("ghost_layout");

    const std::vector<int> kurd{50, 57, 58, 60, 62, 64, 65, 67, 69}; // D3, then A3 Bb3 C4 D4 E4 F4 G4 A4
    const std::vector<GhostNote> others{{1, 1, 0.0, 0.0, 0.8, 61.0}, // C#4, lacking
                                        {1, 1, 1.0, 0.0, 0.8, 57.0}, // A3, on its field
                                        {1, 1, 2.0, 0.0, 0.8, 61.0}, // C#4 again
                                        {2, 1, 3.0, 0.0, 0.6, std::nullopt}};
    const std::vector<int> pitches = GhostLayout::pitches(kurd, others);
    std::vector<int> expected = kurd;
    expected.push_back(61);
    report.expect(pitches == expected, "the hand pan's notes, then each note it lacks once");

    const std::vector<int> columns = GhostLayout::columns(pitches, Handedness::right_handed);
    std::vector<int> with_it = kurd; // a hand pan that has C#4
    with_it.push_back(61);
    report.expect(columns == ui::RollLayout::columns(with_it, Handedness::right_handed) && columns[0] == 0,
                  "the gap where a hand pan with that note would have it, the ding in the middle");

    report.expect(GhostLayout::column_of(others[1], pitches, columns) == columns[1] &&
                      GhostLayout::column_of(others[0], pitches, columns) == columns.back() &&
                      !GhostLayout::column_of(others[3], pitches, columns),
                  "a note on its field's column, a lacking one on its gap, none without a pitch");

    report.expect(GhostLayout::step_of(5.0, 0.25, 16) == 4.0 && GhostLayout::step_of(1.0, 0.25, 16) == 4.0 &&
                      GhostLayout::step_of(0.5, 0.0, 16) == 0.0,
                  "a card longer than the part folded onto it");
    return report.finish();
}
