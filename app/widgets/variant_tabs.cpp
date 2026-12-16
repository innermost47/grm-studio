// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/variant_tabs.hpp"

#include "app/style/typefaces.hpp"
#include "constants/parts.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
VariantTabs::VariantTabs()
{
    setTooltip("Variants: click to show one, + to make a copy of it, drag one onto another to copy it there");
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
}

void VariantTabs::show(int count, int shown)
{
    count_ = juce::jlimit(1, parts::SECTION_VARIANTS_MAX, count);
    shown_ = juce::jlimit(0, count_ - 1, shown);
    repaint();
}

void VariantTabs::set_playing(int variant)
{
    if (variant == playing_)
        return;
    playing_ = variant;
    repaint();
}

int VariantTabs::slots() const { return count_ < parts::SECTION_VARIANTS_MAX ? count_ + 1 : count_; }

juce::Rectangle<float> VariantTabs::slot_bounds(int slot) const
{
    const float width = static_cast<float>(conductor::VARIANT_TAB);
    return {static_cast<float>(slot) * (width + static_cast<float>(spacing::XS)), 0.0f, width,
            static_cast<float>(getHeight())};
}

int VariantTabs::slot_at(float x) const
{
    for (int s = 0; s < slots(); ++s)
        if (slot_bounds(s).getHorizontalRange().contains(x))
            return s;
    return -1;
}

juce::Rectangle<float> VariantTabs::cross_bounds() const
{
    const juce::Rectangle<float> tab = slot_bounds(shown_);
    const float side = static_cast<float>(conductor::VARIANT_CROSS);
    return {tab.getRight() - side, tab.getY(), side, side};
}

void VariantTabs::paint(juce::Graphics& g)
{
    g.setFont(Typefaces::get().strong(typography::CAPTION));
    for (int s = 0; s < slots(); ++s)
    {
        const juce::Rectangle<float> tab = slot_bounds(s).reduced(0.0f, borders::HAIRLINE);
        const bool shown = s == shown_, target = dragging_ && s == target_ && s != pressed_;
        g.setColour(juce::Colour(shown ? colours::RAISED : colours::PANEL));
        g.fillRoundedRectangle(tab, borders::CORNER);
        g.setColour(juce::Colour(target ? colours::SIGNAL : shown ? colours::ACCENT : colours::LINE));
        g.drawRoundedRectangle(tab, borders::CORNER, borders::HAIRLINE);
        g.setColour(juce::Colour(shown ? colours::ACCENT : s == over_ ? colours::TEXT : colours::TEXT_DIM));
        g.drawText(s < count_ ? juce::String::charToString(static_cast<juce::juce_wchar>('A' + s)) : juce::String("+"),
                   tab, juce::Justification::centred, false);
        if (s == playing_)
        {
            g.setColour(juce::Colour(colours::SIGNAL));
            const float dot = conductor::PLAYING_DOT;
            g.fillEllipse(tab.getX() + borders::CORNER / 2.0f, tab.getY() + borders::CORNER / 2.0f, dot, dot);
        }
    }
    if (over_ == shown_ && count_ > 1 && !dragging_)
    {
        const juce::Rectangle<float> cross = cross_bounds().reduced(static_cast<float>(conductor::VARIANT_CROSS) / 4.0f);
        g.setColour(juce::Colour(colours::TEXT));
        g.drawLine({cross.getTopLeft(), cross.getBottomRight()}, borders::HAIRLINE);
        g.drawLine({cross.getTopRight(), cross.getBottomLeft()}, borders::HAIRLINE);
    }
}

void VariantTabs::mouseMove(const juce::MouseEvent& e)
{
    const int over = slot_at(e.position.x);
    if (over != over_)
    {
        over_ = over;
        repaint();
    }
}

void VariantTabs::mouseExit(const juce::MouseEvent&)
{
    over_ = -1;
    repaint();
}

void VariantTabs::mouseDown(const juce::MouseEvent& e)
{
    pressed_ = slot_at(e.position.x);
    dragging_ = false;
}

void VariantTabs::mouseDrag(const juce::MouseEvent& e)
{
    if (pressed_ < 0 || pressed_ >= count_ || e.getDistanceFromDragStart() < conductor::DRAG_THRESHOLD)
        return;
    dragging_ = true;
    target_ = slot_at(e.position.x);
    repaint();
}

void VariantTabs::mouseUp(const juce::MouseEvent& e)
{
    const int pressed = pressed_, target = target_;
    const bool dragged = dragging_;
    pressed_ = target_ = -1;
    dragging_ = false;
    repaint();
    if (dragged)
    {
        if (target >= 0 && target != pressed && on_copy)
            on_copy(pressed, target);
        return;
    }
    if (pressed == shown_ && count_ > 1 && cross_bounds().contains(e.position))
    {
        if (on_remove)
            on_remove(pressed);
        return;
    }
    if (pressed >= count_)
    {
        if (on_add)
            on_add();
        return;
    }
    if (pressed >= 0 && on_show)
        on_show(pressed);
}
} // namespace grms::ui
