// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The design system holds: the contrast ratio as WCAG 2.1 defines it, every role readable against the surfaces it is
// drawn on (text 4.5, controls and graphics 3), the typefaces, icons and equations loaded from the binary, the level
// meter's fall (20 dB in 1.7 s) and its hold, and both pages drawn: the foundations with the palette's own colours,
// the components at every scale.
#include <cstdint>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/style/contrast.hpp"
#include "app/style/icon_library.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/equations_panel.hpp"
#include "app/widgets/meter_ballistics.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/icons.hpp"
#include "constants/ui/meter.hpp"
#include "support/test_report.hpp"
#include "tools/components_sheet.hpp"
#include "tools/design_system_sheet.hpp"

using namespace grms;

namespace
{
std::string hex(std::uint32_t colour)
{
    return juce::String::toHexString(static_cast<int>(colour & 0xffffffu)).paddedLeft('0', 6).toStdString();
}

void readable(test::TestReport& report, std::uint32_t front, std::uint32_t back, double needed, const char* what)
{
    const double ratio = ui::Contrast::ratio(front, back);
    report.expect(ratio >= needed, std::string(what) + " (" + hex(front) + " on " + hex(back) + "): " +
                                       std::to_string(ratio) + " >= " + std::to_string(needed));
}
} // namespace

int main()
{
    test::TestReport report("design_system");
    const juce::ScopedJuceInitialiser_GUI juce;

    // the definition: black on white is 21, a colour on itself 1; #767676 is the lightest grey that passes 4.5 on
    // white, #777777 just fails
    report.expect_near(ui::Contrast::ratio(0xff000000, 0xffffffff), 21.0, 1e-12, "black on white is 21");
    report.expect_near(ui::Contrast::ratio(0xff3a5f8c, 0xff3a5f8c), 1.0, 1e-12, "a colour on itself is 1");
    report.expect(ui::Contrast::ratio(0xff767676, 0xffffffff) >= ui::Contrast::TEXT, "#767676 on white passes 4.5");
    report.expect(ui::Contrast::ratio(0xff777777, 0xffffffff) < ui::Contrast::TEXT, "#777777 on white fails 4.5");

    using namespace ui::colours;
    for (const std::uint32_t surface : {WINDOW, PANEL, RAISED})
    {
        readable(report, TEXT, surface, ui::Contrast::TEXT, "text");
        readable(report, TEXT_DIM, surface, ui::Contrast::TEXT, "dim text");
        readable(report, ACCENT, surface, ui::Contrast::TEXT, "accent, also written (a button on)");
        readable(report, SIGNAL, surface, ui::Contrast::NON_TEXT, "signal");
        readable(report, RIGHT_HAND, surface, ui::Contrast::NON_TEXT, "right hand");
        readable(report, LEFT_HAND, surface, ui::Contrast::NON_TEXT, "left hand");
        readable(report, REFUSED, surface, ui::Contrast::NON_TEXT, "refused");
        for (const std::uint32_t temper : TEMPER)
            readable(report, temper, surface, ui::Contrast::NON_TEXT, "temper series");
    }

    const auto& type = ui::Typefaces::get();
    report.expect(type.body(13.0f).getTypefacePtr()->getName() == "Noto Sans", "body is Noto Sans");
    report.expect(type.strong(13.0f).getTypefacePtr()->getStyle() == "Bold", "strong is Noto Sans bold");
    report.expect(type.italic(13.0f).getTypefacePtr()->getStyle() == "Italic", "italic is Noto Sans italic");
    report.expect(type.brand(22.0f).getTypefacePtr()->getName() == "Michroma", "the brand is Michroma");

    tools::DesignSystemSheet sheet;
    const juce::Image page = sheet.createComponentSnapshot(sheet.getLocalBounds(), true, 1.0f);
    report.expect(page.getWidth() == tools::DesignSystemSheet::WIDTH &&
                      page.getHeight() == tools::DesignSystemSheet::HEIGHT,
                  "the page is drawn at its size");
    for (std::size_t i = 0; i < tools::DesignSystemSheet::PALETTE.size(); ++i)
    {
        const auto& named = tools::DesignSystemSheet::PALETTE[i];
        const int x = tools::DesignSystemSheet::MARGIN + static_cast<int>(i) * tools::DesignSystemSheet::SWATCH_STEP +
                      tools::DesignSystemSheet::SWATCH_WIDTH / 2;
        const int y = tools::DesignSystemSheet::PALETTE_TOP + tools::DesignSystemSheet::SWATCH_HEIGHT / 2;
        report.expect(page.getPixelAt(x, y).getARGB() == named.colour,
                      std::string("swatch ") + named.name + " drawn in its colour");
    }

    for (std::size_t i = 0; i < ui::icons::COUNT; ++i)
        report.expect(ui::IconLibrary::get().has(static_cast<ui::Icon>(i)),
                      std::string("icon ") + ui::icons::FILES[i] + " loaded");
    report.expect(ui::EquationsPanel().loaded(), "the GRM's equations loaded");

    // a full-scale sample, then silence read every 100 ms: the bar falls 20 dB in 1.7 s, the mark holds 1.5 s first
    ui::MeterBallistics channel;
    channel.feed(1.0f, 0.0);
    report.expect(channel.clipped() && channel.level_db() == 0.0f, "full scale lights the lamp and the bar");
    float hold_at_hold_time = 0.0f, hold_after = 0.0f;
    for (int frame = 1; frame <= 17; ++frame)
    {
        channel.feed(0.0f, frame * 0.1);
        if (frame == 15)
            hold_at_hold_time = channel.hold_db();
        if (frame == 16)
            hold_after = channel.hold_db();
    }
    report.expect_near(channel.level_db(), -20.0, 1e-4, "the bar falls 20 dB in 1.7 s");
    report.expect(hold_at_hold_time == 0.0f, "the mark holds for 1.5 s");
    report.expect(hold_after < 0.0f, "then it falls");
    channel.reset_clip();
    report.expect(!channel.clipped(), "a click puts the lamp out");
    report.expect(ui::MeterBallistics::position(ui::meter::FLOOR_DB) == 0.0f &&
                      ui::MeterBallistics::position(0.0f) == 1.0f,
                  "the scale runs from the floor to full scale");

    tools::ComponentsSheet components;
    for (const float scale : {1.0f, 1.5f, 2.0f})
    {
        const juce::Image drawn = components.createComponentSnapshot(components.getLocalBounds(), true, scale);
        report.expect(drawn.getWidth() == juce::roundToInt(tools::ComponentsSheet::WIDTH * scale),
                      "the components drawn at scale " + std::to_string(scale));
    }
    return report.finish();
}
