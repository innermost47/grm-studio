// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/style/icon_library.hpp"

#include "app/style/assets.hpp"

namespace grms::ui
{
const IconLibrary& IconLibrary::get()
{
    static const IconLibrary library;
    return library;
}

IconLibrary::IconLibrary()
{
    for (std::size_t i = 0; i < icons::COUNT; ++i)
    {
        const auto xml = Assets::svg(icons::FILES[i]);
        if (xml == nullptr)
            continue;
        const auto box = juce::StringArray::fromTokens(xml->getStringAttribute("viewBox"), " ,", "");
        if (box.size() == 4)
            grids_[i] = {box[0].getFloatValue(), box[1].getFloatValue(), box[2].getFloatValue(),
                         box[3].getFloatValue()};
        if (const auto drawable = juce::Drawable::createFromSVG(*xml))
            outlines_[i] = drawable->getOutlineAsPath();
    }
}

void IconLibrary::draw(juce::Graphics& g, Icon icon, juce::Rectangle<float> area, juce::Colour colour) const
{
    const auto i = static_cast<std::size_t>(icon);
    if (!has(icon))
        return;
    g.setColour(colour);
    g.fillPath(outlines_[i], juce::RectanglePlacement(juce::RectanglePlacement::centred).getTransformToFit(grids_[i],
                                                                                                           area));
}

bool IconLibrary::has(Icon icon) const
{
    const auto i = static_cast<std::size_t>(icon);
    return i < icons::COUNT && !outlines_[i].isEmpty() && !grids_[i].isEmpty();
}
} // namespace grms::ui
