// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A dialog inside the window: the window veiled behind it, a panel in its middle with the GRM's equations in a side
// column, a title, a close button, and the content it shows, at the height the content asks for.
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/equations_panel.hpp"
#include "app/widgets/icon_button.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
class Modal : public juce::Component
{
public:
    // `content` must outlive the modal; the dialog `width` wide (held within the window)
    Modal(const juce::String& title, juce::Component& content, int content_height,
          int width = dimensions::MODAL_WIDTH);

    std::function<void()> on_close;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // the dialog's panel, centred in the modal's bounds
    juce::Rectangle<int> dialog() const;

private:
    juce::String title_;
    juce::Component& content_;
    int content_height_, width_;
    EquationsPanel equations_;
    IconButton close_;
};
} // namespace grms::ui
