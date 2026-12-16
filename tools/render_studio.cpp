// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window, saved for Anthony to look at in renders/studio.png at the root (and for the README): the first
// session (app/studio_application.hpp) opened without a sound card at 48 kHz, blocks of 128, given two parts (a groove,
// a fill) and four cards (an intro and a verse on the groove, the fill twice, an outro played twice, its second time
// a variant: the fill), the piece played for three seconds, the window drawn as its display would draw it then
// (renders/studio.png); then the view dived into the hand pan, the verse's groove composed in the roll while the verse
// loops (renders/studio_roll.png).
#include <array>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/ui/conductor.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/conductor.hpp"
#include "models/section_variant.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "constants/ui/studio_layout.hpp"
#include "tools/png_capture.hpp"

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 1125;      // three seconds
constexpr int DIVE_BLOCKS = 375;  // one second: the view dived, the groove playing alone
constexpr double FRAME = 1.0 / 60.0; // s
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
        session.set_conductor(piece);
        session.set_tempo(96.0);
        session.transport().play();
        view.refresh();

        std::vector<float> left(BLOCK), right(BLOCK);
        std::array<float*, 2> outputs{left.data(), right.data()};
        double seconds = 0.0, next_frame = 0.0;
        for (int b = 0; b < BLOCKS; ++b)
        {
            audio.process(outputs.data(), 2, BLOCK);
            seconds += BLOCK / RATE;
            if (seconds >= next_frame)
            {
                view.advance(seconds);
                next_frame += FRAME;
            }
        }
        if (!grms::tools::capture_png(view, juce::File(GRMS_RENDERS_DIR).getChildFile("studio.png")))
            return 1;

        // dived into the hand pan, composing its groove while it plays alone
        view.compose(0, 1);
        for (int b = 0; b < DIVE_BLOCKS; ++b)
        {
            audio.process(outputs.data(), 2, BLOCK);
            seconds += BLOCK / RATE;
            if (seconds >= next_frame)
            {
                view.advance(seconds);
                next_frame += FRAME;
            }
        }
        if (!grms::tools::capture_png(view, juce::File(GRMS_RENDERS_DIR).getChildFile("studio_roll.png")))
            return 1;
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return 0;
}
