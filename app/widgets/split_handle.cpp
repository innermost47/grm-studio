// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/split_handle.hpp"

#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
SplitHandle::SplitHandle()
{
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
    setRepaintsOnMouseActivity(false);
}

void SplitHandle::paint(juce::Graphics& g)
{
    const float y = static_cast<float>(getHeight()) / 2.0f;
    g.setColour(juce::Colour(over_ ? colours::ACCENT : colours::LINE));
    g.drawLine(0.0f, y, static_cast<float>(getWidth()), y, over_ ? borders::RING : borders::HAIRLINE);
}

void SplitHandle::mouseEnter(const juce::MouseEvent&)
{
    over_ = true;
    repaint();
}

void SplitHandle::mouseExit(const juce::MouseEvent&)
{
    if (isMouseButtonDown())
        return;
    over_ = false;
    repaint();
}

void SplitHandle::mouseDown(const juce::MouseEvent&)
{
    if (on_start)
        on_start();
}

void SplitHandle::mouseDrag(const juce::MouseEvent& e)
{
    if (on_drag)
        on_drag(e.getDistanceFromDragStartY());
}

void SplitHandle::mouseUp(const juce::MouseEvent&)
{
    over_ = isMouseOver();
    repaint();
    if (on_end)
        on_end();
}
} // namespace grms::ui
