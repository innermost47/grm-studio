// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/choice_stepper.hpp"

#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
ChoiceStepper::ChoiceStepper(const juce::String& tooltip) : text_height_(typography::CAPTION)
{
    setTooltip(tooltip);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
}

void ChoiceStepper::show(const juce::String& text, bool dim)
{
    if (text == text_ && dim == dim_)
        return;
    text_ = text;
    dim_ = dim;
    repaint();
}

void ChoiceStepper::set_justification(juce::Justification justification)
{
    justification_ = justification;
    repaint();
}

void ChoiceStepper::set_text_height(float height)
{
    text_height_ = height;
    repaint();
}

int ChoiceStepper::preferred_width() const
{
    const juce::Font font = Typefaces::get().body(text_height_);
    return static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(font, text_))) + spacing::XS +
           2 * conductor::STEPPER_ARROW;
}

void ChoiceStepper::paint(juce::Graphics& g)
{
    juce::Rectangle<float> area = getLocalBounds().toFloat();
    const juce::Rectangle<float> before = area.removeFromLeft(static_cast<float>(conductor::STEPPER_ARROW));
    const juce::Rectangle<float> after = area.removeFromRight(static_cast<float>(conductor::STEPPER_ARROW));
    g.setFont(Typefaces::get().body(text_height_));
    g.setColour(juce::Colour(over_ ? colours::ACCENT : dim_ ? colours::TEXT_DIM : colours::TEXT));
    g.drawText(text_, area, justification_, true);
    if (!over_)
        return;
    const auto arrow = [&](juce::Rectangle<float> box, bool left) {
        const juce::Point<float> c = box.getCentre();
        const float h = box.getWidth() * 0.3f;
        juce::Path p;
        p.addTriangle(left ? c.x + h * 0.6f : c.x - h * 0.6f, c.y - h, left ? c.x + h * 0.6f : c.x - h * 0.6f, c.y + h,
                      left ? c.x - h * 0.6f : c.x + h * 0.6f, c.y);
        g.fillPath(p);
    };
    arrow(before, true);
    arrow(after, false);
}

void ChoiceStepper::mouseEnter(const juce::MouseEvent&)
{
    over_ = true;
    repaint();
}

void ChoiceStepper::mouseExit(const juce::MouseEvent&)
{
    over_ = false;
    repaint();
}

void ChoiceStepper::mouseUp(const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown() || e.getNumberOfClicks() > 1)
        return;
    step(e.getPosition().x < getWidth() / 2 ? -1 : 1);
}

void ChoiceStepper::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int direction = wheel_.feed(wheel.deltaY, static_cast<double>(e.eventTime.toMilliseconds()));
    if (direction != 0)
        step(-direction); // the wheel down: the choice after
}

void ChoiceStepper::step(int direction)
{
    if (on_step)
        on_step(direction);
}
} // namespace grms::ui
