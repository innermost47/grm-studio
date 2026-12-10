// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window as it opens, saved for Anthony to look at in renders/studio.png at the root: the first session
// (app/studio_application.hpp) opened without a sound card at 48 kHz, blocks of 128, two fields struck at once (two
// hands), the second again once its finger is ready (the same field: no travel), played for half a second, the window
// drawn as its display would draw it then.
#include <array>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "constants/finger.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/ui/studio_layout.hpp"
#include "tools/png_capture.hpp"

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 188;       // half a second
constexpr double FRAME = 1.0 / 60.0; // s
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
        view.refresh();

        const auto strike = [&audio](std::size_t field) { audio.play(0, grms::handpan::D_KURD[field], 100); };
        strike(0);
        strike(3);
        const int ready_again = static_cast<int>(RATE / grms::finger::TAP_RATE.value / BLOCK) + 1;
        std::vector<float> left(BLOCK), right(BLOCK);
        std::array<float*, 2> outputs{left.data(), right.data()};
        double seconds = 0.0, next_frame = 0.0;
        for (int b = 0; b < BLOCKS; ++b)
        {
            if (b == ready_again)
                strike(3);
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
    }
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return 0;
}
