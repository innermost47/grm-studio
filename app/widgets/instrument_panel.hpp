// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The column beside the room (the validated mockup, 10/12/2026): the instrument picked, what it is, where it stands
// relative to the listener, and the level at the ears (app/widgets/peak_meter.hpp), read every frame here and fed to
// the meter.
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/peak_meter.hpp"

namespace grms::ui
{
class InstrumentPanel : public juce::Component
{
public:
    explicit InstrumentPanel(StudioAudio& audio);

    // what is shown read again (a session opened, something moved)
    void refresh();

    // a frame of the display at `seconds` (VBlankAttachment; also for a panel drawn without a display): the meter fed
    // the ears' peaks, the level told falling as a PPM does or rising to them
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // a section's heading, then its rows of (name, value), from `top`; the height used
    float paint_section(juce::Graphics& g, const juce::String& heading,
                        const std::vector<std::pair<juce::String, juce::String>>& rows, float top) const;

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    PeakMeter meter_;
    float ears_db_;              // the level told
    double last_frame_ = 0.0;
    juce::Rectangle<int> level_; // where it is told
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
