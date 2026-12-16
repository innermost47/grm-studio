// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/repeat_order.hpp"

#include <algorithm>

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

void RepeatOrder::paint(juce::Graphics& g)
{
    const float width = cell_width();
    g.setFont(Typefaces::get().body(typography::CAPTION));
    for (std::size_t r = 0; r < order_.size(); ++r)
    {
        const juce::Rectangle<float> cell{static_cast<float>(r) * width, 0.0f, width, static_cast<float>(getHeight())};
        const bool varied = order_[r] > 0;
        g.setColour(juce::Colour(varied ? colours::ACCENT : variants_ > 1 ? colours::TEXT : colours::TEXT_DIM));
        g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + order_[r])), cell,
                   juce::Justification::centred, false);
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
