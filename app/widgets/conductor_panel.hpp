// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor under the room (docs/architecture.md section 5): the transport (app/widgets/transport_bar.hpp) beside
// the strip of cards (app/widgets/conductor_strip.hpp), and at the right, always there, the master card
// (app/widgets/master_card.hpp): the same space to compose and to play live.
#pragma once

#include <cstddef>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/conductor_strip.hpp"
#include "app/widgets/master_card.hpp"
#include "app/widgets/transport_bar.hpp"

namespace grms::ui
{
class ConductorPanel : public juce::Component
{
public:
    explicit ConductorPanel(StudioAudio& audio);

    ConductorStrip& strip() { return strip_; }
    MasterCard& master() { return master_; }

    // the session opened or changed
    void refresh();
    // the instrument picked (its index in the project), lit on the cards and the master card
    void set_picked(std::size_t instrument);

    // a frame of the display at `seconds`, for a panel drawn without one
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    TransportBar transport_;
    ConductorStrip strip_;
    MasterCard master_;
};
} // namespace grms::ui
