// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's menus as the look and feel draws them (app/style/studio_look_and_feel.hpp), for the components sheet
// (tools/components_sheet.hpp): the bar, File open under it (its items, their shortcuts, a sub-menu, a separator, an
// item that cannot be used).
#pragma once

#include <array>

#include <juce_gui_basics/juce_gui_basics.h>

#include "constants/ui/sizes.hpp"

namespace grms::tools
{
class MenuSample : public juce::Component
{
public:
    static constexpr int WIDTH = 300, MENU_WIDTH = 240, BAR_ITEM = 56;

    MenuSample() { setSize(WIDTH, height()); }

    static int height()
    {
        int h = ui::dimensions::MENU_BAR + 2 * ui::spacing::XS;
        for (const Item& item : ITEMS)
            h += item.separator ? ui::spacing::MD : ui::dimensions::MENU_ITEM;
        return h;
    }

    // each part clipped to its own bounds, as its window would (the look and feel fills what it is given)
    void paint(juce::Graphics& g) override
    {
        juce::LookAndFeel& look = getLookAndFeel();
        juce::MenuBarComponent bar;
        {
            const juce::Graphics::ScopedSaveState state(g);
            g.reduceClipRegion(0, 0, getWidth(), ui::dimensions::MENU_BAR);
            look.drawMenuBarBackground(g, getWidth(), ui::dimensions::MENU_BAR, false, bar);
            const char* names[] = {"File", "Edit"};
            for (int i = 0; i < 2; ++i)
            {
                const juce::Graphics::ScopedSaveState item(g);
                g.setOrigin(i * BAR_ITEM, 0);
                g.reduceClipRegion(0, 0, BAR_ITEM, ui::dimensions::MENU_BAR);
                look.drawMenuBarItem(g, BAR_ITEM, ui::dimensions::MENU_BAR, i, names[i], i == 0, i == 0, true, bar);
            }
        }
        const juce::Graphics::ScopedSaveState state(g);
        g.setOrigin(0, ui::dimensions::MENU_BAR);
        g.reduceClipRegion(0, 0, MENU_WIDTH, getHeight() - ui::dimensions::MENU_BAR);
        look.drawPopupMenuBackground(g, MENU_WIDTH, getHeight() - ui::dimensions::MENU_BAR);
        int y = ui::spacing::XS;
        for (const Item& item : ITEMS)
        {
            const int h = item.separator ? ui::spacing::MD : ui::dimensions::MENU_ITEM;
            const juce::Graphics::ScopedSaveState line(g);
            g.reduceClipRegion(0, y, MENU_WIDTH, h);
            look.drawPopupMenuItem(g, {0, y, MENU_WIDTH, h}, item.separator, item.active, item.highlighted, false,
                                   item.sub_menu, item.text, item.shortcut, nullptr, nullptr);
            y += h;
        }
    }

private:
    struct Item
    {
        const char* text;
        const char* shortcut;
        bool separator, active, highlighted, sub_menu;
    };
    static constexpr std::array<Item, 8> ITEMS{{
        {"New", "Ctrl+N", false, true, false, false},
        {"Open...", "Ctrl+O", false, true, false, false},
        {"Open Recent", "", false, true, true, true},
        {"", "", true, true, false, false},
        {"Save", "Ctrl+S", false, true, false, false},
        {"Save As...", "Shift+Ctrl+S", false, false, false, false},
        {"", "", true, true, false, false},
        {"Quit", "Ctrl+Q", false, true, false, false},
    }};
};
} // namespace grms::tools
