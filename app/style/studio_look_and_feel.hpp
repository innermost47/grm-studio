// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's look and feel, one for the whole interface and every instrument in it: JUCE's colour ids set from the
// roles (constants/ui/colours.hpp), its fonts from the studio's typefaces (app/style/typefaces.hpp), and how each of
// JUCE's controls is drawn: knobs as an arc over a track around a raised body, buttons and fields as raised surfaces
// outlined by a hairline (the accent when on), switches as a pill, lists with the caret icon.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class StudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StudioLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float start_angle,
                          float end_angle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& background,
                              bool highlighted, bool down) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int height) override;
    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool highlighted, bool down) override;
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool down, int button_x, int button_y,
                      int button_width, int button_height, juce::ComboBox& box) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool separator, bool active,
                           bool highlighted, bool ticked, bool sub_menu, const juce::String& text,
                           const juce::String& shortcut, const juce::Drawable* icon,
                           const juce::Colour* text_colour) override;
    juce::Font getPopupMenuFont() override;
    void getIdealPopupMenuItemSize(const juce::String& text, bool separator, int standard_height, int& width,
                                   int& height) override;

    int getDefaultMenuBarHeight() override;
    void drawMenuBarBackground(juce::Graphics& g, int width, int height, bool over_bar,
                               juce::MenuBarComponent& bar) override;
    void drawMenuBarItem(juce::Graphics& g, int width, int height, int index, const juce::String& text, bool over_item,
                         bool open, bool over_bar, juce::MenuBarComponent& bar) override;
    juce::Font getMenuBarFont(juce::MenuBarComponent& bar, int index, const juce::String& text) override;

    // a raised surface: filled, washed with the text colour under the mouse or held down, outlined by `outline`, all
    // at `alpha` (a control that cannot be used is faint)
    static void draw_surface(juce::Graphics& g, juce::Rectangle<float> area, bool highlighted, bool down,
                             juce::Colour outline, float alpha);
};
} // namespace grms::ui
