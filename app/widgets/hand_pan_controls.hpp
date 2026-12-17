// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan picked (app/widgets/instrument_controls.hpp; the validated mockup, 10/12/2026): its scale and each of its
// notes, the ding first, the fields in a grid, chosen in place, the drawing of the room following at once; its height,
// on a stand (one on the lap follows the body).
#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "app/widgets/instrument_controls.hpp"

namespace grms::ui
{
class HandPanControls final : public InstrumentControls
{
public:
    explicit HandPanControls(StudioAudio& audio);

    void show(std::size_t instrument) override;
    juce::String summary() const override;
    int preferred_height() const override;

    ChoiceStepper& scale() { return scale_; }
    ChoiceStepper& note(std::size_t field) { return *notes_.at(field); }
    ChoiceStepper& height() { return height_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the instrument's scale stepped to the published one before or after
    void step_scale(int step);
    // field `field`'s note stepped a semitone, within what the published scales span
    void step_note(std::size_t field, int step);
    void step_height(int step);

    ChoiceStepper scale_, height_;
    std::vector<std::unique_ptr<ChoiceStepper>> notes_; // the ding first
};
} // namespace grms::ui
