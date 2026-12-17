// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument of any kind drawn alone, as the room draws it (app/room/instrument_figure.hpp), seen from above and
// filling the picture: what a card shows of it where the room is not (app/widgets/load_card.hpp).
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/room/instrument_figure.hpp"

namespace grms::ui
{
class InstrumentPicture : public juce::Component
{
public:
    // `figure` drawn (app/room/instrument_figures.hpp: InstrumentFigures::alone)
    void show(std::unique_ptr<InstrumentFigure> figure);

    void paint(juce::Graphics& g) override;

private:
    std::unique_ptr<InstrumentFigure> figure_;
};
} // namespace grms::ui
