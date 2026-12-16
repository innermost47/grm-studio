// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/top_bar.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/rooms.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "scene/room/room_acoustics.hpp"

namespace grms::ui
{
namespace
{
juce::String number(double value) { return juce::String(value, value == std::floor(value) ? 0 : 1); }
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

    auto area = getLocalBounds().reduced(spacing::XXL, 0);
    area.removeFromRight(dimensions::ICON_BUTTON + spacing::LG);
    const juce::Font brand = Typefaces::get().brand(typography::DISPLAY);
    const juce::String name = "GRM STUDIO";
    const int brand_width = static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(brand, name)));
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(brand);
    g.drawText(name, area.removeFromLeft(brand_width), juce::Justification::centredLeft);
    area.removeFromLeft(spacing::XXL);

    g.setFont(Typefaces::get().body(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    const juce::String dot = juce::String::fromUTF8("  \xc2\xb7  ");
    if (StudioSession* session = audio_.session())
    {
        const StudioSetup& setup = session->setup();
        const RoomAcoustics acoustics(setup.project.room, setup.project.air);
        double t60 = 0.0;
        for (const double band : rooms::MID_BANDS)
            t60 += acoustics.reverb_time(band) / static_cast<double>(rooms::MID_BANDS.size());
        const juce::String times = juce::String::fromUTF8(" \xc3\x97 ");
        const juce::String room = juce::String(setup.project.room_name) + ", " + number(setup.project.room.size.x) + times +
                                  number(setup.project.room.size.y) + times + number(setup.project.room.size.z) + " m" + dot + "T60 " + juce::String(t60, 2) + " s" +
                                  dot + (setup.project.head == ListenerHead::kemar ? "KEMAR" : "KU100");
        g.drawText(room, area, juce::Justification::centredLeft);
        const juce::String spent = "audio " + juce::String(static_cast<int>(std::lround(100.0f * shown_load_))) +
                                   " %" + dot + juce::String(shown_xruns_) + " xruns" + dot +
                                   juce::String(setup.sample_rate / 1000.0, 1) + " kHz" + dot +
                                   juce::String(setup.block) + " samples" + dot + juce::String(setup.threads) +
                                   " threads";
        g.drawText(spent, area, juce::Justification::centredRight);
    }
    else
        g.drawText(audio_.status(), area, juce::Justification::centredLeft);
}
} // namespace grms::ui
