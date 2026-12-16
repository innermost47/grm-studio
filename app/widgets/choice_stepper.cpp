// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/choice_stepper.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/icon_library.hpp"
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
    editor_.setJustification(juce::Justification::centredLeft);
    editor_.setIndents(spacing::XS, 0);
    editor_.onReturnKey = [this] { finish_rename(true); };
    editor_.onFocusLost = [this] { finish_rename(true); };
    editor_.onEscapeKey = [this] { finish_rename(false); };
    addChildComponent(editor_);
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
    juce::Rectangle<float> room = getLocalBounds().toFloat().reduced(arrow, 0.0f);
    if (renamable())
        room.removeFromRight(static_cast<float>(dimensions::NAME_PENCIL + spacing::SM));
    const float width = std::min(text_width(), room.getWidth());
    const float x = justification_.testFlags(juce::Justification::right)  ? room.getRight() - width
                    : justification_.testFlags(juce::Justification::left) ? room.getX()
                                                                          : room.getCentreX() - width / 2.0f;
    return {x, room.getY(), width, room.getHeight()};
}

int ChoiceStepper::preferred_width() const
{
    return static_cast<int>(std::ceil(text_width())) + 2 * conductor::STEPPER_ARROW +
           (renamable() ? dimensions::NAME_PENCIL + spacing::SM : 0);
}

juce::Rectangle<float> ChoiceStepper::pencil() const
{
    if (!renamable())
        return {};
    const juce::Rectangle<float> area = text_area();
    const auto size = static_cast<float>(dimensions::NAME_PENCIL);
    return {area.getRight() + static_cast<float>(conductor::STEPPER_ARROW + spacing::SM),
            area.getCentreY() - size / 2.0f, size, size};
}

void ChoiceStepper::rename()
{
    if (!renamable())
        return;
    editor_.setFont(Typefaces::get().body(text_height_));
    editor_.setText(text_, juce::dontSendNotification);
    resized();
    editor_.setVisible(true);
    editor_.selectAll();
    editor_.grabKeyboardFocus();
}

void ChoiceStepper::finish_rename(bool keep)
{
    if (!editor_.isVisible())
        return;
    editor_.setVisible(false);
    const juce::String name = editor_.getText().trim();
    if (keep && name.isNotEmpty() && name != text_ && on_rename)
        on_rename(name);
}

void ChoiceStepper::resized()
{
    // the name typed over where it is drawn, as wide as the room left to it
    juce::Rectangle<float> room = getLocalBounds().toFloat().reduced(static_cast<float>(conductor::STEPPER_ARROW), 0.0f);
    room.removeFromRight(static_cast<float>(dimensions::NAME_PENCIL + spacing::SM));
    editor_.setBounds(room.toNearestInt());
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
    if (renamable() && !editor_.isVisible())
        IconLibrary::get().draw(g, Icon::edit, pencil(), juce::Colour(over_ ? colours::ACCENT : colours::TEXT_DIM));
}

void ChoiceStepper::enablementChanged()
{
    setAlpha(isEnabled() ? 1.0f : opacity::DISABLED); // nothing to choose: dimmed, deaf to the mouse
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
    const juce::Rectangle<float> text = text_area();
    if (renamable())
    {
        // the pencil renames; the text waits for a double-click; only the arrows step
        if (pencil().expanded(static_cast<float>(spacing::SM)).contains(e.position))
            rename();
        else if (e.position.x < text.getX() || e.position.x > text.getRight())
            step(e.position.x < text.getCentreX() ? -1 : 1);
        return;
    }
    step(e.position.x < text.getCentreX() ? -1 : 1);
}

void ChoiceStepper::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (text_area().contains(e.position))
        rename();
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
