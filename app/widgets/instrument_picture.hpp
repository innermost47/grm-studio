// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument drawn alone, as the room draws it (app/room/hand_pan_figure.hpp), seen from above its player's side
// and filling the picture: what a card shows of it where the room is not (app/widgets/load_card.hpp).
#pragma once

#include <optional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/room/hand_pan_figure.hpp"
#include "models/handpan/sound_model.hpp"

namespace grms::ui
{
class InstrumentPicture : public juce::Component
{
public:
    void show(const handpan::SoundModel& sound);

    void paint(juce::Graphics& g) override;

private:
    std::optional<HandPanFigure> figure_;
};
} // namespace grms::ui
