// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instrument picked on a player's card (app/widgets/stand_column.hpp), under the cards (the validated mockup,
// 10/12/2026; Anthony, 16/12/2026): its scale and each of its notes, the ding first, chosen in place
// (app/widgets/choice_stepper.hpp), the drawing of the room following at once; its height, on a stand (one on the lap
// follows the body); where it stands relative to the listener; and the level at the ears (app/widgets/peak_meter.hpp),
// read every frame here and fed to the meter.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/peak_meter.hpp"

namespace grms::ui
{
class InstrumentPanel : public juce::Component
{
public:
    explicit InstrumentPanel(StudioAudio& audio);

    // the instrument changed here (its notes, its height): every part of the studio reads the session again
    std::function<void()> on_changed;

    // the instrument shown (its index in the project)
    void pick(std::size_t instrument);
    std::size_t picked() const { return instrument_; }

    // what is shown read again (a session opened, something moved)
    void refresh();

    // a frame of the display at `seconds` (VBlankAttachment; also for a panel drawn without a display): the meter fed
    // the ears' peaks, the level told falling as a PPM does or rising to them
    void advance(double seconds);

    ChoiceStepper& scale() { return scale_; }
    ChoiceStepper& note(std::size_t field) { return *notes_.at(field); }
    ChoiceStepper& height() { return height_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // a section's heading, then its rows of (name, value), from `top`; the height used
    float paint_section(juce::Graphics& g, const juce::String& heading,
                        const std::vector<std::pair<juce::String, juce::String>>& rows, float top) const;
    // the instrument's scale stepped to the published one before or after
    void step_scale(int step);
    // field `field`'s note stepped a semitone, within what the published scales span
    void step_note(std::size_t field, int step);
    void step_height(int step);

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    ChoiceStepper scale_, height_;
    std::vector<std::unique_ptr<ChoiceStepper>> notes_; // the ding first
    PeakMeter meter_;
    float ears_db_;              // the level told
    double last_frame_ = 0.0;
    juce::Rectangle<int> level_; // where it is told
    int place_top_ = 0;          // where the place is drawn, under the controls
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
