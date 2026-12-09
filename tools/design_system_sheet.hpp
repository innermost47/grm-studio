// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The design system on one page, for Anthony to look at: the raw palette, the roles it fills, the temper series, the
// type scale, and a panel drawn with them. Rendered by tools/render_design_system.cpp, checked by its test.
#pragma once

#include <array>
#include <cstdint>
#include <tuple>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/style/studio_look_and_feel.hpp"
#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "models/ui/named_colour.hpp"

namespace grms::tools
{
class DesignSystemSheet : public juce::Component
{
public:
    static constexpr int WIDTH = 1180, HEIGHT = 630, MARGIN = 40;
    static constexpr int SWATCH_WIDTH = 80, SWATCH_HEIGHT = 44, SWATCH_STEP = 92;
    static constexpr int PALETTE_TOP = 120; // where the raw palette's swatches start, for the test to look at

    static constexpr std::array<ui::NamedColour, 12> PALETTE{{
        {"graphite deep", ui::palette::GRAPHITE_DEEP},
        {"graphite", ui::palette::GRAPHITE},
        {"graphite raised", ui::palette::GRAPHITE_RAISED},
        {"graphite line", ui::palette::GRAPHITE_LINE},
        {"steel white", ui::palette::STEEL_WHITE},
        {"steel grey", ui::palette::STEEL_GREY},
        {"straw light", ui::palette::STRAW_LIGHT},
        {"straw", ui::palette::STRAW},
        {"bronze", ui::palette::BRONZE},
        {"purple", ui::palette::PURPLE},
        {"blue", ui::palette::BLUE},
        {"blue pale", ui::palette::BLUE_PALE},
    }};

    static constexpr std::array<ui::NamedColour, 8> ROLES{{
        {"window", ui::colours::WINDOW},
        {"panel", ui::colours::PANEL},
        {"raised", ui::colours::RAISED},
        {"line", ui::colours::LINE},
        {"text", ui::colours::TEXT},
        {"text dim", ui::colours::TEXT_DIM},
        {"accent", ui::colours::ACCENT},
        {"signal", ui::colours::SIGNAL},
    }};

    DesignSystemSheet()
    {
        setLookAndFeel(&look_);
        setSize(WIDTH, HEIGHT);
    }

    ~DesignSystemSheet() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override
    {
        const auto& type = ui::Typefaces::get();
        g.fillAll(juce::Colour(ui::colours::WINDOW));

        g.setColour(juce::Colour(ui::colours::TEXT));
        g.setFont(type.brand(ui::typography::DISPLAY));
        g.drawText("GRM STUDIO", MARGIN, MARGIN - 6, 600, 32, juce::Justification::centredLeft);
        g.setColour(juce::Colour(ui::colours::TEXT_DIM));
        g.setFont(type.body(ui::typography::BODY));
        g.drawText("Design system: tempered steel. Graphite surfaces, steel white text, and the colours heated steel "
                   "takes, from straw to blue.",
                   MARGIN, MARGIN + 28, WIDTH - 2 * MARGIN, 20, juce::Justification::centredLeft);

        section(g, "PALETTE", PALETTE_TOP - 22);
        swatches(g, PALETTE, PALETTE_TOP, true);

        const int roles_top = PALETTE_TOP + 104;
        section(g, "ROLES", roles_top - 22);
        swatches(g, ROLES, roles_top, false);

        const int temper_top = roles_top + 104;
        section(g, "TEMPER SERIES", temper_top - 22);
        temper(g, temper_top);

        const int type_top = temper_top + 58;
        section(g, "TYPE", type_top - 22);
        type_scale(g, type_top);

        sample_panel(g, juce::Rectangle<int>(760, type_top - 4, WIDTH - MARGIN - 760, 210));
    }

private:
    static void section(juce::Graphics& g, const char* title, int y)
    {
        g.setColour(juce::Colour(ui::colours::TEXT_DIM));
        g.setFont(ui::Typefaces::get().heading(ui::typography::SMALL));
        g.drawText(title, MARGIN, y, 400, 16, juce::Justification::centredLeft);
    }

    template <std::size_t N>
    static void swatches(juce::Graphics& g, const std::array<ui::NamedColour, N>& colours, int y, bool hex)
    {
        const auto& type = ui::Typefaces::get();
        for (std::size_t i = 0; i < N; ++i)
        {
            const int x = MARGIN + static_cast<int>(i) * SWATCH_STEP;
            const auto box = juce::Rectangle<int>(x, y, SWATCH_WIDTH, SWATCH_HEIGHT).toFloat();
            g.setColour(juce::Colour(colours[i].colour));
            g.fillRoundedRectangle(box, ui::borders::CORNER);
            g.setColour(juce::Colour(ui::colours::LINE));
            g.drawRoundedRectangle(box.reduced(0.5f), ui::borders::CORNER, ui::borders::HAIRLINE);
            g.setColour(juce::Colour(ui::colours::TEXT));
            g.setFont(type.body(ui::typography::SMALL));
            g.drawText(colours[i].name, x, y + SWATCH_HEIGHT + ui::spacing::SM, SWATCH_STEP, 14,
                       juce::Justification::centredLeft);
            g.setColour(juce::Colour(ui::colours::TEXT_DIM));
            g.setFont(type.body(ui::typography::CAPTION));
            const juce::String below =
                hex ? juce::String::toHexString(static_cast<int>(colours[i].colour & 0xffffffu)).paddedLeft('0', 6)
                          .toUpperCase()
                    : juce::String(name_of(colours[i].colour));
            g.drawText(below, x, y + SWATCH_HEIGHT + ui::spacing::SM + 14, SWATCH_STEP, 12,
                       juce::Justification::centredLeft);
        }
    }

    // the raw colour a role takes, by name
    static const char* name_of(std::uint32_t colour)
    {
        for (const auto& named : PALETTE)
            if (named.colour == colour)
                return named.name;
        return "";
    }

    static void temper(juce::Graphics& g, int y)
    {
        const int width = (static_cast<int>(PALETTE.size()) * SWATCH_STEP - (SWATCH_STEP - SWATCH_WIDTH)) /
                          static_cast<int>(ui::colours::TEMPER.size());
        for (std::size_t i = 0; i < ui::colours::TEMPER.size(); ++i)
        {
            g.setColour(juce::Colour(ui::colours::TEMPER[i]));
            g.fillRoundedRectangle(juce::Rectangle<int>(MARGIN + static_cast<int>(i) * width, y, width - 4, 16)
                                       .toFloat(),
                                   ui::borders::CORNER);
        }
    }

    static void type_scale(juce::Graphics& g, int y)
    {
        const auto& type = ui::Typefaces::get();
        // what each line shows, the font it shows, a sample, its colour
        const std::tuple<const char*, juce::Font, const char*, std::uint32_t> lines[] = {
            {"display 22 / Michroma", type.brand(ui::typography::DISPLAY), "GRM STUDIO", ui::colours::TEXT},
            {"heading 16 / bold", type.strong(ui::typography::HEADING), "Export the arrangement", ui::colours::TEXT},
            {"body 13 / regular", type.body(ui::typography::BODY),
             "Nine tone fields ring together in the room, heard through the listener's head.", ui::colours::TEXT},
            {"body 13 / italic", type.italic(ui::typography::BODY), "Solved by the GRM from published measurements.",
             ui::colours::TEXT_DIM},
            {"small 11 / heading", type.heading(ui::typography::SMALL), "HAND PAN  -  D KURD", ui::colours::TEXT_DIM},
            {"caption 10 / regular", type.body(ui::typography::CAPTION), "Strike   Sympathy   Detune   Width",
             ui::colours::TEXT_DIM},
        };
        int top = y;
        for (const auto& [label, font, sample, colour] : lines)
        {
            g.setColour(juce::Colour(ui::colours::TEXT_DIM));
            g.setFont(type.body(ui::typography::CAPTION));
            g.drawText(label, MARGIN, top, 150, 28, juce::Justification::centredLeft);
            g.setColour(juce::Colour(colour));
            g.setFont(font);
            g.drawText(sample, MARGIN + 160, top, 540, 28, juce::Justification::centredLeft);
            top += 34;
        }
    }

    static void sample_panel(juce::Graphics& g, juce::Rectangle<int> area)
    {
        const auto& type = ui::Typefaces::get();
        const auto box = area.toFloat();
        g.setColour(juce::Colour(ui::colours::PANEL));
        g.fillRoundedRectangle(box, ui::borders::CORNER);
        g.setColour(juce::Colour(ui::colours::LINE));
        g.drawRoundedRectangle(box.reduced(0.5f), ui::borders::CORNER, ui::borders::HAIRLINE);

        auto inner = area.reduced(ui::spacing::LG);
        g.setColour(juce::Colour(ui::colours::TEXT_DIM));
        g.setFont(type.heading(ui::typography::SMALL));
        g.drawText("A PANEL", inner.removeFromTop(16), juce::Justification::centredLeft);
        inner.removeFromTop(ui::spacing::MD);

        g.setColour(juce::Colour(ui::colours::TEXT));
        g.setFont(type.body(ui::typography::BODY));
        g.drawFittedText("Text reads on the panel; the accent marks a value, the signal what plays.",
                         inner.removeFromTop(40), juce::Justification::topLeft, 2);
        inner.removeFromTop(ui::spacing::MD);

        g.setFont(type.strong(ui::typography::HEADING));
        g.setColour(juce::Colour(ui::colours::ACCENT));
        g.drawText("62 %", inner.removeFromTop(24), juce::Justification::centredLeft);
        inner.removeFromTop(ui::spacing::MD);

        auto bar = inner.removeFromTop(6).toFloat();
        g.setColour(juce::Colour(ui::colours::LINE));
        g.fillRoundedRectangle(bar, 3.0f);
        g.setColour(juce::Colour(ui::colours::ACCENT));
        g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * 0.62f), 3.0f);
        inner.removeFromTop(ui::spacing::LG);

        auto row = inner.removeFromTop(26);
        const auto button = row.removeFromLeft(96).toFloat();
        g.setColour(juce::Colour(ui::colours::RAISED));
        g.fillRoundedRectangle(button, ui::borders::CORNER);
        g.setColour(juce::Colour(ui::colours::ACCENT));
        g.drawRoundedRectangle(button.reduced(0.5f), ui::borders::CORNER, ui::borders::HAIRLINE);
        g.setFont(type.heading(ui::typography::SMALL));
        g.drawText("PLAY", button, juce::Justification::centred);
        row.removeFromLeft(ui::spacing::MD);
        g.setColour(juce::Colour(ui::colours::SIGNAL));
        g.fillRect(row.removeFromLeft(2));
        g.setColour(juce::Colour(ui::colours::TEXT_DIM));
        g.setFont(type.body(ui::typography::CAPTION));
        g.drawText("  playhead", row, juce::Justification::centredLeft);
    }

    ui::StudioLookAndFeel look_;
};
} // namespace grms::tools
