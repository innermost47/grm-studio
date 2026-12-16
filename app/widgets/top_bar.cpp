// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/top_bar.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/icon_library.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/room_text.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "scene/room/room_acoustics.hpp"

namespace grms::ui
{
namespace
{
const juce::String BRAND = "GRM STUDIO";
const juce::String DOT = juce::String::fromUTF8("  \xc2\xb7  ");
} // namespace

TopBar::TopBar(StudioAudio& audio)
    : audio_(audio), settings_("Sound card", Icon::settings), frames_(this, [this](double seconds) { advance(seconds); })
{
    settings_.onClick = [this] {
        if (on_settings)
            on_settings();
    };
    addAndMakeVisible(settings_);
}

int TopBar::preferred_height() { return dimensions::BUTTON_HEIGHT + 2 * spacing::XL; }

void TopBar::advance(double seconds)
{
    worst_load_ = std::max(worst_load_, audio_.load());
    if (seconds - window_start_ >= meter::LOAD_WINDOW_SECONDS)
    {
        shown_load_ = worst_load_;
        shown_xruns_ = audio_.xruns();
        worst_load_ = 0.0f;
        window_start_ = seconds;
        repaint();
    }
}

void TopBar::resized()
{
    settings_.setBounds(getLocalBounds()
                            .reduced(spacing::XXL, 0)
                            .removeFromRight(dimensions::ICON_BUTTON)
                            .withSizeKeepingCentre(dimensions::ICON_BUTTON, dimensions::ICON_BUTTON));
}

void TopBar::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::WINDOW));
    g.setColour(juce::Colour(colours::LINE));
    g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));

    const juce::Font brand = Typefaces::get().brand(typography::DISPLAY);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(brand);
    g.drawText(BRAND, getLocalBounds().reduced(spacing::XXL, 0), juce::Justification::centredLeft);

    const juce::Rectangle<int> area = told_area();
    g.setFont(Typefaces::get().body(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    if (StudioSession* session = audio_.session())
    {
        const StudioSetup& setup = session->setup();
        g.drawText(room_text(), area, juce::Justification::centredLeft);
        // what can be changed shows it at first sight: a pencil after the room (Anthony, 16/12/2026)
        IconLibrary::get().draw(g, Icon::edit, pencil_area(),
                                juce::Colour(isMouseOver() && room_area().contains(getMouseXYRelative().toFloat())
                                                 ? colours::ACCENT
                                                 : colours::TEXT_DIM));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        const juce::String spent = "audio " + juce::String(static_cast<int>(std::lround(100.0f * shown_load_))) +
                                   " %" + DOT + juce::String(shown_xruns_) + " xruns" + DOT +
                                   juce::String(setup.sample_rate / 1000.0, 1) + " kHz" + DOT +
                                   juce::String(setup.block) + " samples" + DOT + juce::String(setup.threads) +
                                   " threads";
        g.drawText(spent, area, juce::Justification::centredRight);
    }
    else
        g.drawText(audio_.status(), area, juce::Justification::centredLeft);
}

juce::Rectangle<int> TopBar::told_area() const
{
    auto area = getLocalBounds().reduced(spacing::XXL, 0);
    area.removeFromRight(dimensions::ICON_BUTTON + spacing::LG);
    const juce::Font brand = Typefaces::get().brand(typography::DISPLAY);
    area.removeFromLeft(static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(brand, BRAND))) +
                        spacing::XXL);
    return area;
}

juce::String TopBar::room_text() const
{
    const StudioSession* session = audio_.session();
    if (session == nullptr)
        return {};
    const StudioProject& project = session->setup().project;
    const double t60 = RoomAcoustics(project.room, project.air).told_reverb_time();
    return juce::String(project.room_name) + ", " + RoomText::size(project.room.size) + DOT + RoomText::reverb(t60) +
           DOT + (project.head == ListenerHead::kemar ? "KEMAR" : "KU100");
}

juce::Rectangle<float> TopBar::pencil_area() const
{
    const juce::Rectangle<int> area = told_area();
    const float told =
        std::ceil(juce::GlyphArrangement::getStringWidth(Typefaces::get().body(typography::BODY), room_text()));
    const auto side = static_cast<float>(dimensions::NAME_PENCIL);
    return juce::Rectangle<float>(side, side).withCentre(
        {static_cast<float>(area.getX()) + told + spacing::SM + side / 2.0f, static_cast<float>(area.getCentreY())});
}

juce::Rectangle<float> TopBar::room_area() const
{
    if (audio_.session() == nullptr)
        return {};
    const auto left = static_cast<float>(told_area().getX());
    return {left, 0.0f, pencil_area().getRight() - left, static_cast<float>(getHeight())};
}

void TopBar::mouseMove(const juce::MouseEvent& e)
{
    setMouseCursor(room_area().contains(e.position) ? juce::MouseCursor::PointingHandCursor
                                                   : juce::MouseCursor::NormalCursor);
    repaint(room_area().toNearestInt());
}

void TopBar::mouseExit(const juce::MouseEvent&) { repaint(room_area().toNearestInt()); }

void TopBar::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mouseWasDraggedSinceMouseDown() && room_area().contains(e.position) && on_room)
        on_room();
}

juce::String TopBar::getTooltip()
{
    return room_area().contains(getMouseXYRelative().toFloat()) ? "Build the room" : juce::String();
}
} // namespace grms::ui
