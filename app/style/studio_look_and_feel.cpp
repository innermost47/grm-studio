// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/style/studio_look_and_feel.hpp"

#include <utility>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"

namespace grms::ui
{
StudioLookAndFeel::StudioLookAndFeel()
{
    const juce::Colour window(colours::WINDOW), panel(colours::PANEL), raised(colours::RAISED),
        line(colours::LINE), text(colours::TEXT), dim(colours::TEXT_DIM), accent(colours::ACCENT);

    // JUCE's own scheme first (window, widget, menu, outline, text, fill, highlighted text and fill, menu text), so
    // that whatever is not set below still wears the studio's colours
    setColourScheme({window, raised, panel, line, text, raised, text, accent, text});

    const std::pair<int, juce::Colour> roles[] = {
        {juce::ResizableWindow::backgroundColourId, window},
        {juce::DocumentWindow::textColourId, text},
        {juce::Label::textColourId, text},
        {juce::TextButton::buttonColourId, raised},
        {juce::TextButton::buttonOnColourId, raised},
        {juce::TextButton::textColourOffId, text},
        {juce::TextButton::textColourOnId, accent},
        {juce::ToggleButton::textColourId, text},
        {juce::ToggleButton::tickColourId, accent},
        {juce::ToggleButton::tickDisabledColourId, dim},
        {juce::Slider::rotarySliderFillColourId, accent},
        {juce::Slider::rotarySliderOutlineColourId, line},
        {juce::Slider::thumbColourId, text},
        {juce::Slider::trackColourId, accent},
        {juce::Slider::backgroundColourId, line},
        {juce::ComboBox::backgroundColourId, raised},
        {juce::ComboBox::outlineColourId, line},
        {juce::ComboBox::textColourId, text},
        {juce::ComboBox::arrowColourId, dim},
        {juce::PopupMenu::backgroundColourId, panel},
        {juce::PopupMenu::textColourId, text},
        {juce::PopupMenu::highlightedBackgroundColourId, raised},
        {juce::PopupMenu::highlightedTextColourId, accent},
        {juce::TextEditor::backgroundColourId, raised},
        {juce::TextEditor::outlineColourId, line},
        {juce::TextEditor::focusedOutlineColourId, accent},
        {juce::TextEditor::textColourId, text},
        {juce::TextEditor::highlightColourId, accent.withAlpha(0.3f)},
        {juce::CaretComponent::caretColourId, accent},
        {juce::ScrollBar::thumbColourId, line},
        {juce::TooltipWindow::backgroundColourId, panel},
        {juce::TooltipWindow::outlineColourId, line},
        {juce::TooltipWindow::textColourId, text},
        {juce::AlertWindow::backgroundColourId, panel},
        {juce::AlertWindow::textColourId, text},
        {juce::AlertWindow::outlineColourId, line},
    };
    for (const auto& [id, colour] : roles)
        setColour(id, colour);
}

juce::Typeface::Ptr StudioLookAndFeel::getTypefaceForFont(const juce::Font& font)
{
    return Typefaces::get().face_for(font);
}
} // namespace grms::ui
