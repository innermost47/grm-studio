// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bar along the top of the window: the studio's name, the room the listener sits in (its size, its reverberation
// time [ISO3382], the head heard through), and what the audio thread spends (the worst callback of each second, read
// every frame, and the callbacks that glitched), with the button to the sound card's settings.
#pragma once

#include <cstdint>
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/icon_button.hpp"

namespace grms::ui
{
class TopBar : public juce::Component
{
public:
    explicit TopBar(StudioAudio& audio);

    // called when the settings button is clicked
    std::function<void()> on_settings;

    // a frame of the display at `seconds` (VBlankAttachment; also for a bar drawn without a display)
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void resized() override;

    // the height the bar asks for
    static int preferred_height();

private:
    StudioAudio& audio_;
    IconButton settings_;
    float worst_load_ = 0.0f, shown_load_ = 0.0f;
    std::uint64_t shown_xruns_ = 0; // the callbacks that glitched since the session opened
    double window_start_ = 0.0;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
