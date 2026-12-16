// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/repeat_order.hpp"

#include <algorithm>
#include <numbers>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
RepeatOrder::RepeatOrder()
{
    setTooltip("The variant each repeat plays: click a repeat, or scroll over it, to change it");
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
}

void RepeatOrder::show(std::vector<int> order, int variants)
{
    if (order == order_ && variants == variants_)
        return;
    order_ = std::move(order);
    variants_ = variants;
    repaint();
}

void RepeatOrder::set_playing(int repeat, double progress)
{
    if (repeat == playing_ && (repeat < 0 || progress == progress_))
        return;
    playing_ = repeat;
    progress_ = progress;
    repaint();
}

float RepeatOrder::cell_width() const
{
    return order_.empty() ? 0.0f
                          : std::min(static_cast<float>(conductor::ORDER_CELL),
                                     static_cast<float>(getWidth()) / static_cast<float>(order_.size()));
}

int RepeatOrder::repeat_at(float x) const
{
    const float width = cell_width();
    if (width <= 0.0f || x < 0.0f)
        return -1;
    const auto repeat = static_cast<int>(x / width);
    return repeat < static_cast<int>(order_.size()) ? repeat : -1;
}

void RepeatOrder::paint_letter(juce::Graphics& g, juce::Rectangle<float> cell, int variant, juce::Colour colour,
                               double progress)
{
    const float side = std::min(cell.getWidth(), cell.getHeight());
    if (progress >= 0.0)
    {
        const float radius = side / 2.0f - borders::RING;
        const juce::Point<float> centre = cell.getCentre();
        g.setColour(juce::Colour(colours::LINE));
        g.drawEllipse(juce::Rectangle<float>(radius * 2.0f, radius * 2.0f).withCentre(centre), borders::HAIRLINE);
        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, 0.0f,
                          static_cast<float>(2.0 * std::numbers::pi * std::clamp(progress, 0.0, 1.0)), true);
        g.setColour(juce::Colour(colours::SIGNAL));
        g.strokePath(arc, juce::PathStrokeType(borders::RING, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    }
    g.setFont(Typefaces::get().strong(std::min(typography::BODY, side * 0.6f)));
    g.setColour(colour);
    g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + variant)), cell,
               juce::Justification::centred, false);
}

void RepeatOrder::paint(juce::Graphics& g)
{
    const float width = cell_width();
    for (std::size_t r = 0; r < order_.size(); ++r)
    {
        const juce::Rectangle<float> cell{static_cast<float>(r) * width, 0.0f, width, static_cast<float>(getHeight())};
        const bool varied = order_[r] > 0;
        paint_letter(g, cell, order_[r],
                     juce::Colour(varied ? colours::ACCENT : variants_ > 1 ? colours::TEXT : colours::TEXT_DIM),
                     static_cast<int>(r) == playing_ ? progress_ : -1.0);
    }
}

void RepeatOrder::mouseUp(const juce::MouseEvent& e)
{
    const int repeat = repeat_at(e.position.x);
    if (repeat >= 0 && !e.mouseWasDraggedSinceMouseDown() && on_step)
        on_step(repeat, 1);
}

void RepeatOrder::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int repeat = repeat_at(e.position.x);
    const int direction = wheel_.feed(wheel.deltaY, static_cast<double>(e.eventTime.toMilliseconds()));
    if (repeat >= 0 && direction != 0 && on_step)
        on_step(repeat, -direction);
}
} // namespace grms::ui
