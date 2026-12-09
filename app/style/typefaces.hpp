// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The interface's typefaces, loaded once from the binary (assets/fonts/, SIL Open Font License 1.1): Noto Sans in three
// faces for everything read, Michroma for the studio's name. Fonts are asked for by what they are for, at a height of
// the type scale (constants/ui/typography.hpp).
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace grms::ui
{
class Typefaces
{
public:
    // the typefaces, loaded on first use (on the message thread)
    static const Typefaces& get();

    juce::Font body(float height) const;    // Noto Sans regular
    juce::Font strong(float height) const;  // Noto Sans bold
    juce::Font italic(float height) const;  // Noto Sans italic
    juce::Font heading(float height) const; // Noto Sans bold, spaced out, for upper-case titles
    juce::Font brand(float height) const;   // Michroma

    // the face a font asks for by its style or its name (for the look and feel, when JUCE builds a font itself)
    juce::Typeface::Ptr face_for(const juce::Font& font) const;

private:
    Typefaces();

    juce::Typeface::Ptr regular_, bold_, italic_, brand_;
};
} // namespace grms::ui
