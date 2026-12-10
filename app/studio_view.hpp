// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window content (the validated mockup, 10/12/2026): the bar along the top, the room seen from the
// listener, the conductor under it (the transport and the cards of the piece), the column of the instrument picked;
// the sound card's settings in a modal. The keys 1 to 9 strike the
// hand pan's fields, the ding first.
#pragma once

#include <memory>

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/conductor_panel.hpp"
#include "app/widgets/instrument_panel.hpp"
#include "app/widgets/modal.hpp"
#include "app/widgets/room_view.hpp"
#include "app/widgets/top_bar.hpp"

namespace grms::ui
{
class StudioView : public juce::Component
{
public:
    explicit StudioView(StudioAudio& audio);

    // the session opened, or changed: every part reads it again
    void refresh();

    // a frame of the display at `seconds`, for a view drawn without one (each part follows the display by itself)
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void open_settings();
    void close_settings();

    StudioAudio& audio_;
    TopBar top_bar_;
    RoomView room_;
    ConductorPanel conductor_;
    InstrumentPanel panel_;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> device_selector_;
    std::unique_ptr<Modal> settings_;
};
} // namespace grms::ui
