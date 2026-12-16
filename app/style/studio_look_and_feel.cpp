// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/style/studio_look_and_feel.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "app/style/icon_library.hpp"
#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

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

void StudioLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                                         float start_angle, float end_angle, juce::Slider& slider)
{
    const float alpha = slider.isEnabled() ? 1.0f : opacity::DISABLED;
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - dimensions::KNOB_TRACK;
    const auto ring = bounds.withSizeKeepingCentre(diameter, diameter);
    const auto centre = ring.getCentre();
    const float radius = diameter / 2.0f;
    const float angle = start_angle + position * (end_angle - start_angle);
    const juce::PathStrokeType stroke(dimensions::KNOB_TRACK, juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, start_angle, end_angle, true);
    g.setColour(juce::Colour(colours::LINE).withMultipliedAlpha(alpha));
    g.strokePath(track, stroke);

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, start_angle, angle, true);
    g.setColour(juce::Colour(colours::ACCENT).withMultipliedAlpha(alpha));
    g.strokePath(value, stroke);

    const auto body = ring.reduced(dimensions::KNOB_TRACK + static_cast<float>(spacing::XS));
    g.setColour(juce::Colour(colours::RAISED));
    g.fillEllipse(body);
    g.setColour(juce::Colour(colours::LINE));
    g.drawEllipse(body.reduced(borders::HAIRLINE / 2.0f), borders::HAIRLINE);

    const float inner = body.getWidth() / 2.0f;
    const auto at = [&](float share) {
        return centre.getPointOnCircumference(inner * share, angle);
    };
    g.setColour(juce::Colour(colours::TEXT).withMultipliedAlpha(alpha));
    g.drawLine(juce::Line<float>(at(0.3f), at(0.85f)), borders::RING * 1.5f);
}

void StudioLookAndFeel::draw_surface(juce::Graphics& g, juce::Rectangle<float> area, bool highlighted, bool down,
                                     juce::Colour outline, float alpha)
{
    g.setColour(juce::Colour(colours::RAISED).withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(area, borders::CORNER);
    if (highlighted || down)
    {
        g.setColour(juce::Colour(colours::TEXT).withAlpha(alpha * (down ? opacity::PRESSED : opacity::HOVER)));
        g.fillRoundedRectangle(area, borders::CORNER);
    }
    g.setColour(outline.withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(area.reduced(borders::HAIRLINE / 2.0f), borders::CORNER, borders::HAIRLINE);
}

void StudioLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                             bool highlighted, bool down)
{
    const juce::Colour outline(button.getToggleState() ? colours::ACCENT : colours::LINE);
    draw_surface(g, button.getLocalBounds().toFloat(), highlighted && button.isEnabled(), down, outline,
                 button.isEnabled() ? 1.0f : opacity::DISABLED);
}

juce::Font StudioLookAndFeel::getTextButtonFont(juce::TextButton&, int)
{
    return Typefaces::get().heading(typography::SMALL);
}

void StudioLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const juce::Colour colour(button.getToggleState() ? colours::ACCENT : colours::TEXT);
    g.setColour(colour.withMultipliedAlpha(button.isEnabled() ? 1.0f : opacity::DISABLED));
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawText(button.getButtonText().toUpperCase(), button.getLocalBounds().reduced(spacing::MD, 0),
               juce::Justification::centred, false);
}

void StudioLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    const bool on = button.getToggleState();
    const float alpha = button.isEnabled() ? 1.0f : opacity::DISABLED;
    const auto bounds = button.getLocalBounds();
    const auto pill = bounds.withWidth(dimensions::SWITCH_WIDTH)
                          .withSizeKeepingCentre(dimensions::SWITCH_WIDTH, dimensions::SWITCH_HEIGHT)
                          .withX(bounds.getX())
                          .toFloat();
    const float round = pill.getHeight() / 2.0f;

    g.setColour(juce::Colour(on ? colours::ACCENT : colours::RAISED).withMultipliedAlpha(on ? 0.25f * alpha : alpha));
    g.fillRoundedRectangle(pill, round);
    if (highlighted)
    {
        g.setColour(juce::Colour(colours::TEXT).withAlpha(opacity::HOVER));
        g.fillRoundedRectangle(pill, round);
    }
    g.setColour(juce::Colour(on ? colours::ACCENT : colours::LINE).withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(pill.reduced(borders::HAIRLINE / 2.0f), round, borders::HAIRLINE);

    const float dot = pill.getHeight() - 2.0f * static_cast<float>(spacing::XS) - borders::HAIRLINE;
    const float dot_x = on ? pill.getRight() - round - dot / 2.0f : pill.getX() + round - dot / 2.0f;
    g.setColour(juce::Colour(on ? colours::ACCENT : colours::TEXT_DIM).withMultipliedAlpha(alpha));
    g.fillEllipse(dot_x, pill.getCentreY() - dot / 2.0f, dot, dot);

    g.setColour(juce::Colour(colours::TEXT).withMultipliedAlpha(alpha));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(button.getButtonText(), bounds.withTrimmedLeft(dimensions::SWITCH_WIDTH + spacing::MD),
               juce::Justification::centredLeft, true);
}

void StudioLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool down, int, int, int, int,
                                     juce::ComboBox& box)
{
    const auto area = juce::Rectangle<int>(width, height).toFloat();
    draw_surface(g, area, box.isMouseOver(true), down,
                 juce::Colour(box.hasKeyboardFocus(true) ? colours::ACCENT : colours::LINE),
                 box.isEnabled() ? 1.0f : opacity::DISABLED);
    const float icon = static_cast<float>(height) - 2.0f * static_cast<float>(dimensions::ICON_PADDING) - 2.0f;
    IconLibrary::get().draw(g, Icon::caret_down,
                            juce::Rectangle<float>(area.getRight() - static_cast<float>(spacing::MD) - icon,
                                                   area.getCentreY() - icon / 2.0f, icon, icon),
                            juce::Colour(colours::TEXT_DIM));
}

juce::Font StudioLookAndFeel::getComboBoxFont(juce::ComboBox&) { return Typefaces::get().body(typography::BODY); }

void StudioLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(box.getLocalBounds().withTrimmedRight(box.getHeight()).reduced(spacing::XS, 0));
    label.setFont(getComboBoxFont(box));
}

void StudioLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    const auto area = juce::Rectangle<int>(width, height).toFloat();
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE));
    g.drawRect(area, borders::HAIRLINE);
}

void StudioLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool separator,
                                          bool active, bool highlighted, bool ticked, bool sub_menu,
                                          const juce::String& text, const juce::String& shortcut,
                                          const juce::Drawable*, const juce::Colour*)
{
    if (separator)
    {
        g.setColour(juce::Colour(colours::LINE));
        g.fillRect(area.withSizeKeepingCentre(area.getWidth() - 2 * spacing::MD, 1));
        return;
    }
    if (highlighted && active)
    {
        g.setColour(juce::Colour(colours::RAISED));
        g.fillRect(area);
    }
    const bool accent = ticked || (highlighted && active);
    const float alpha = active ? 1.0f : opacity::DISABLED;
    g.setColour(juce::Colour(accent ? colours::ACCENT : colours::TEXT).withMultipliedAlpha(alpha));
    g.setFont(getPopupMenuFont());
    auto line = area.reduced(spacing::LG, 0);
    if (sub_menu) // a chevron pointing to the menu it opens
    {
        const auto tip = line.removeFromRight(spacing::LG).toFloat().getCentre();
        juce::Path chevron;
        chevron.startNewSubPath(tip.x - dimensions::MENU_CHEVRON / 2.0f, tip.y - dimensions::MENU_CHEVRON);
        chevron.lineTo(tip.x + dimensions::MENU_CHEVRON / 2.0f, tip.y);
        chevron.lineTo(tip.x - dimensions::MENU_CHEVRON / 2.0f, tip.y + dimensions::MENU_CHEVRON);
        g.strokePath(chevron, juce::PathStrokeType(borders::RING));
    }
    g.drawText(text, line, juce::Justification::centredLeft, true);
    if (shortcut.isNotEmpty())
    {
        g.setColour(juce::Colour(colours::TEXT_DIM).withMultipliedAlpha(alpha));
        g.drawText(shortcut, line, juce::Justification::centredRight, true);
    }
}

juce::Font StudioLookAndFeel::getPopupMenuFont() { return Typefaces::get().body(typography::BODY); }

void StudioLookAndFeel::getIdealPopupMenuItemSize(const juce::String& text, bool separator, int, int& width,
                                                  int& height)
{
    height = separator ? spacing::MD : dimensions::MENU_ITEM;
    // the text and its shortcut (as JUCE measures them), a margin on each side, room for a chevron
    width = juce::roundToInt(std::ceil(juce::GlyphArrangement::getStringWidth(getPopupMenuFont(), text))) +
            2 * spacing::LG + spacing::XXL;
}

int StudioLookAndFeel::getDefaultMenuBarHeight() { return dimensions::MENU_BAR; }

void StudioLookAndFeel::drawMenuBarBackground(juce::Graphics& g, int width, int height, bool,
                                              juce::MenuBarComponent&)
{
    g.fillAll(juce::Colour(colours::WINDOW));
    g.setColour(juce::Colour(colours::LINE));
    g.fillRect(juce::Rectangle<float>(0.0f, static_cast<float>(height) - borders::HAIRLINE, static_cast<float>(width),
                                      borders::HAIRLINE));
}

void StudioLookAndFeel::drawMenuBarItem(juce::Graphics& g, int width, int height, int, const juce::String& text,
                                        bool over_item, bool open, bool, juce::MenuBarComponent& bar)
{
    const auto area = juce::Rectangle<int>(width, height);
    if (open || over_item)
    {
        g.setColour(juce::Colour(colours::RAISED));
        g.fillRect(area.withTrimmedBottom(1));
    }
    g.setColour(juce::Colour(open ? colours::ACCENT : colours::TEXT));
    g.setFont(getMenuBarFont(bar, 0, text));
    g.drawText(text, area, juce::Justification::centred, false);
}

juce::Font StudioLookAndFeel::getMenuBarFont(juce::MenuBarComponent&, int, const juce::String&)
{
    return Typefaces::get().body(typography::BODY);
}
} // namespace grms::ui
