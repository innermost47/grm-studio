// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/name_label.hpp"

#include <algorithm>

#include "app/style/icon_library.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
namespace
{
// a label's own margins (juce::Label's), the pencil's room added on the right
constexpr int MARGIN_Y = 1, MARGIN_X = 5;
} // namespace

NameLabel::NameLabel(const juce::Font& typeface, const juce::String& tooltip)
{
    setFont(typeface);
    setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    setEditable(false, true, false);
    setMinimumHorizontalScale(1.0f);
    setTooltip(tooltip);
    setBorderSize({MARGIN_Y, MARGIN_X, MARGIN_Y, MARGIN_X + dimensions::NAME_PENCIL + spacing::SM});
    setRepaintsOnMouseActivity(true);
}

juce::Rectangle<float> NameLabel::pencil() const
{
    const juce::BorderSize<int> margins = getBorderSize();
    const float room = static_cast<float>(getWidth() - margins.getLeftAndRight());
    const float text = juce::GlyphArrangement::getStringWidth(getFont(), getText());
    const float size = dimensions::NAME_PENCIL;
    return {static_cast<float>(margins.getLeft()) + std::clamp(text, 0.0f, room) + spacing::SM,
            (static_cast<float>(getHeight()) - size) / 2.0f, size, size};
}

void NameLabel::paint(juce::Graphics& g)
{
    juce::Label::paint(g);
    if (!isBeingEdited())
        IconLibrary::get().draw(g, Icon::edit, pencil(),
                                juce::Colour(isMouseOver(true) ? colours::ACCENT : colours::TEXT_DIM));
}

void NameLabel::mouseUp(const juce::MouseEvent& event)
{
    if (!event.mouseWasDraggedSinceMouseDown() && pencil().expanded(spacing::SM).contains(event.position))
        showEditor();
    else
        juce::Label::mouseUp(event);
}
} // namespace grms::ui
