// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/style/typefaces.hpp"

#include <ui_assets.h>

#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
juce::Typeface::Ptr load(const char* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor(data, static_cast<std::size_t>(size));
}

juce::Font font(const juce::Typeface::Ptr& face, float height)
{
    return juce::Font(juce::FontOptions(face).withHeight(height));
}
} // namespace

const Typefaces& Typefaces::get()
{
    static const Typefaces typefaces;
    return typefaces;
}

Typefaces::Typefaces()
    : regular_(load(grms_assets::notosansregular_ttf, grms_assets::notosansregular_ttfSize)),
      bold_(load(grms_assets::notosansbold_ttf, grms_assets::notosansbold_ttfSize)),
      italic_(load(grms_assets::notosansitalic_ttf, grms_assets::notosansitalic_ttfSize)),
      brand_(load(grms_assets::michromaregular_ttf, grms_assets::michromaregular_ttfSize))
{
}

juce::Font Typefaces::body(float height) const { return font(regular_, height); }

juce::Font Typefaces::strong(float height) const { return font(bold_, height); }

juce::Font Typefaces::italic(float height) const { return font(italic_, height); }

juce::Font Typefaces::heading(float height) const
{
    return font(bold_, height).withExtraKerningFactor(typography::TRACKING);
}

juce::Font Typefaces::brand(float height) const { return font(brand_, height); }

juce::Typeface::Ptr Typefaces::face_for(const juce::Font& font) const
{
    if (font.getTypefaceName() == brand_->getName())
        return brand_;
    if (font.isBold())
        return bold_;
    if (font.isItalic())
        return italic_;
    return regular_;
}
} // namespace grms::ui
