// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/choice_stepper.hpp"

#include <algorithm>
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

float ChoiceStepper::text_width() const
{
    return std::ceil(juce::GlyphArrangement::getStringWidth(Typefaces::get().body(text_height_), text_)) +
           static_cast<float>(spacing::XS);
}

juce::Rectangle<float> ChoiceStepper::text_area() const
{
    // the text where its justification puts it, an arrow's room kept on each side
    const auto arrow = static_cast<float>(conductor::STEPPER_ARROW);
    const juce::Rectangle<float> room = getLocalBounds().toFloat().reduced(arrow, 0.0f);
    const float width = std::min(text_width(), room.getWidth());
    const float x = justification_.testFlags(juce::Justification::right)  ? room.getRight() - width
                    : justification_.testFlags(juce::Justification::left) ? room.getX()
                                                                          : room.getCentreX() - width / 2.0f;
    return {x, room.getY(), width, room.getHeight()};
}

int ChoiceStepper::preferred_width() const
{
    return static_cast<int>(std::ceil(text_width())) + 2 * conductor::STEPPER_ARROW;
}

void ChoiceStepper::paint(juce::Graphics& g)
{
    // the arrows against the text, either side of it
    const juce::Rectangle<float> area = text_area();
    const auto arrow_width = static_cast<float>(conductor::STEPPER_ARROW);
    const juce::Rectangle<float> before = area.withX(area.getX() - arrow_width).withWidth(arrow_width);
    const juce::Rectangle<float> after = area.withX(area.getRight()).withWidth(arrow_width);
    // what can be changed shows it at first sight (Anthony, 16/12/2026): the value in the accent, its arrows always
    // drawn; the mouse over it only washes it
    if (over_)
    {
        g.setColour(juce::Colour(colours::TEXT).withAlpha(opacity::HOVER));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), borders::CORNER);
    }
    g.setFont(Typefaces::get().body(text_height_));
    g.setColour(juce::Colour(dim_ ? colours::TEXT_DIM : colours::ACCENT));
    g.drawText(text_, area, juce::Justification::centred, true);
    g.setColour(juce::Colour(colours::ACCENT));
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
    step(e.position.x < text_area().getCentreX() ? -1 : 1);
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
