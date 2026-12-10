// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The song's clock in the interface (session/transport.hpp): play (lit while it plays), pause, stop (back to the
// start), the loop over the sections selected, the tempo on a knob; and where the piece is, read every frame: the
// section playing, its bar and beat, the time from the start.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/icon_button.hpp"
#include "app/widgets/knob.hpp"

namespace grms::ui
{
class TransportBar : public juce::Component
{
public:
    explicit TransportBar(StudioAudio& audio);

    // called when the loop is switched (the conductor changed)
    std::function<void()> on_loop;

    // the session opened or changed: its tempo and loop shown again
    void refresh();

    // a frame of the display (VBlankAttachment; also for a bar drawn without a display)
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    StudioAudio& audio_;
    IconButton play_, pause_, stop_, loop_;
    Knob tempo_;
    juce::String position_, clock_;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
