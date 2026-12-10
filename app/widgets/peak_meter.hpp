// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A two-channel level meter: each channel a bar on a scale of the levels broadcasting recommends
// (constants/ui/meter.hpp: under the alignment level, up to the permitted maximum, above it), the mark of its highest
// recent peak, and a clip lamp a click puts out. At every frame of the display (VBlankAttachment) it reads the highest
// samples since the last frame from its source, never from the audio thread directly: the source is whatever the audio
// thread posts.
#pragma once

#include <array>
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/meter_ballistics.hpp"

namespace grms::ui
{
class PeakMeter : public juce::Component
{
public:
    // the highest absolute samples of the left and right channels since it was last asked
    using Source = std::function<std::array<float, 2>()>;

    PeakMeter();

    void set_source(Source source) { source_ = std::move(source); }

    // the peaks read at `seconds`, as each frame does (also for a meter drawn without a display)
    void feed(std::array<float, 2> peaks, double seconds);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;

    // the width two channels ask for
    static int preferred_width();

private:
    void paint_channel(juce::Graphics& g, juce::Rectangle<float> area, const MeterBallistics& channel) const;

    Source source_;
    std::array<MeterBallistics, 2> channels_;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
