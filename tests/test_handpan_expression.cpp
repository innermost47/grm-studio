// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan played with expression (instruments/handpan/handpan_player.hpp, instruments/handpan/handpan_engine.hpp):
// D Kurd at 48 kHz, its ding struck at velocity 100 by a key held, the modes heard half a second later. Bent down, the
// octave sings over the fundamental and the compound fifth (a finger on 'P', the strike at 'O'); bent up, the fifth over
// the others. A finger short of the antinode leaves the mode it should damp ringing more: the imperfections of a bend
// half done. Pressed, the note dies faster the harder the finger presses.
#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "models/gesture.hpp"
#include "models/player_hands.hpp"
#include "support/one_pan.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr double RATE = 48000.0;
constexpr int HEARD_AFTER = 24000;  // samples: half a second
constexpr int MUTE_HEARD_AFTER = 4800; // 0.1 s: a muted note is short
constexpr double DOMINANCE = 2.0;   // a harmonic's mode over each other one, in amplitude
constexpr double BROUGHT_OUT = 10.0; // the octave over the fundamental, against a plain strike's

using Modes = std::array<double, 3>; // the fundamental, the octave, the compound fifth

// the ding's three tuned modes `after` samples after its key is struck with the wheels at `bend` and `press`
Modes struck(const SoundModel& sound, double bend, double press, int after)
{
    HandpanEngine engine(EngineOutput::mono);
    engine.set_model(&sound);
    HandpanPlayer player;
    const PlayerHands hands;
    const Gesture key{0, 0, sound.fields[0].note, 100, TouchKind::strike, {}, HandChoice::automatic, bend, press, true};
    test::OnePan pan{engine, sound};
    player.play(key, 0, pan, hands, nullptr, 0);
    std::vector<float> out(static_cast<std::size_t>(after));
    engine.render(out.data(), after);
    return {engine.amplitude(0, 0), engine.amplitude(0, 1), engine.amplitude(0, 2)};
}

std::string modes(const Modes& m)
{
    return std::to_string(m[0]) + " " + std::to_string(m[1]) + " " + std::to_string(m[2]);
}
} // namespace

int main()
{
    test::TestReport report("handpan_expression");
    Settings settings;
    settings.notes.assign(D_KURD.begin(), D_KURD.end());
    const HandpanModel model = HandpanInstrument::solve(settings, RATE);
    const SoundModel& sound = model.sound();

    const Modes plain = struck(sound, 0.0, 0.0, HEARD_AFTER);
    const Modes octave = struck(sound, -1.0, 0.0, HEARD_AFTER);
    const Modes fifth = struck(sound, 1.0, 0.0, HEARD_AFTER);
    report.expect(octave[1] > DOMINANCE * octave[0] && octave[1] > DOMINANCE * octave[2],
                  "bent down, the octave sings over the others: " + modes(octave));
    report.expect(octave[1] / octave[0] > BROUGHT_OUT * plain[1] / plain[0],
                  "brought out against a plain strike: " + modes(plain));
    report.expect(fifth[2] > DOMINANCE * fifth[0] && fifth[2] > DOMINANCE * fifth[1],
                  "bent up, the compound fifth sings over the others: " + modes(fifth));

    const Modes half_octave = struck(sound, -0.3, 0.0, HEARD_AFTER);
    report.expect(half_octave[2] / half_octave[1] > octave[2] / octave[1],
                  "the finger short of 'P' leaves the fifth ringing more: " + modes(half_octave));

    const Modes open = struck(sound, 0.0, 0.0, MUTE_HEARD_AFTER);
    const Modes light = struck(sound, 0.0, 0.01, MUTE_HEARD_AFTER);
    const Modes hard = struck(sound, 0.0, 1.0, MUTE_HEARD_AFTER);
    report.expect(light[0] < open[0] && hard[0] < light[0],
                  "muted: the harder the finger presses, the faster the note dies: " + std::to_string(open[0]) + " " +
                      std::to_string(light[0]) + " " + std::to_string(hard[0]));
    return report.finish();
}
