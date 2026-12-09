// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How far apart two colours read, as WCAG 2.1 measures it [WCAG21]: the relative luminance of each (sRGB decoded to
// linear light, weighted by the eye's sensitivity), then (L1 + 0.05) / (L2 + 0.05), from 1 (the same) to 21 (black on
// white). Text needs 4.5 against what it is drawn on (success criterion 1.4.3), large text and the parts of a control
// 3 (1.4.3 and 1.4.11). Without JUCE.
//
// [WCAG21] W3C, Web Content Accessibility Guidelines 2.1 (2018, updated 2023): definitions of "relative luminance"
//          and "contrast ratio"; success criteria 1.4.3 Contrast (Minimum) and 1.4.11 Non-text Contrast.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace grms::ui
{
class Contrast
{
public:
    static constexpr double TEXT = 4.5;     // text against its background [WCAG21] 1.4.3
    static constexpr double NON_TEXT = 3.0; // large text, a control's parts, a graphic [WCAG21] 1.4.3, 1.4.11

    // the contrast ratio of two opaque ARGB colours, the same whichever comes first
    static double ratio(std::uint32_t first, std::uint32_t second)
    {
        const double a = luminance(first), b = luminance(second);
        return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
    }

    // the relative luminance of an opaque ARGB colour, 0 for black, 1 for white
    static double luminance(std::uint32_t argb)
    {
        return 0.2126 * linear((argb >> 16) & 0xffu) + 0.7152 * linear((argb >> 8) & 0xffu) +
               0.0722 * linear(argb & 0xffu);
    }

private:
    // an 8-bit sRGB channel in linear light (the threshold as the current WCAG text gives it, 0.04045)
    static double linear(std::uint32_t channel)
    {
        const double c = static_cast<double>(channel) / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    }
};
} // namespace grms::ui
