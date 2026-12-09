// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's look and feel, one for the whole interface and every instrument in it: JUCE's colour ids set from the
// roles (constants/ui/colours.hpp), its fonts from the studio's typefaces (app/style/typefaces.hpp). How each control
// is drawn comes with the components (ticket 12, lot 2).
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class StudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StudioLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;
};
} // namespace grms::ui
