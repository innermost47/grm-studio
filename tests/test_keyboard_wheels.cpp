// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A keyboard's wheels as a player's expression (kit/keyboard_wheels.hpp): the pitch wheel at rest bends nothing, each
// end of its travel bends fully (down -1, up 1), each half evenly; the modulation wheel presses from 0 to 1; values
// out of their range are held to it.
#include "constants/midi.hpp"
#include "kit/keyboard_wheels.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("keyboard_wheels");
    report.expect(KeyboardWheels::bend(midi::PITCH_WHEEL_CENTRE) == 0.0, "the pitch wheel at rest: no bend");
    report.expect(KeyboardWheels::bend(0) == -1.0 && KeyboardWheels::bend(midi::PITCH_WHEEL_MAX) == 1.0,
                  "its ends: -1 down, 1 up");
    report.expect(KeyboardWheels::bend(midi::PITCH_WHEEL_CENTRE / 2) == -0.5 &&
                      KeyboardWheels::bend(midi::PITCH_WHEEL_CENTRE + 1) > 0.0,
                  "each half evenly, the first step up already a bend");
    report.expect(KeyboardWheels::press(0) == 0.0 && KeyboardWheels::press(midi::CONTROLLER_MAX) == 1.0,
                  "the modulation wheel: 0 to 1");
    report.expect(KeyboardWheels::bend(-5) == -1.0 && KeyboardWheels::bend(20000) == 1.0 &&
                      KeyboardWheels::press(200) == 1.0,
                  "values out of range held to it");
    return report.finish();
}
