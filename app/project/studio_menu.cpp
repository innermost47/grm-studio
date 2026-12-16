// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/project/studio_menu.hpp"

#include "constants/ui/commands.hpp"

namespace grms::ui
{
StudioMenu::StudioMenu(juce::ApplicationCommandManager& commands, ProjectDocument& document)
    : commands_(commands), document_(document)
{
    setApplicationCommandManagerToWatch(&commands_);
}

juce::StringArray StudioMenu::getMenuBarNames()
{
    return {commands::FILE_MENU, commands::EDIT_MENU, commands::TRANSPORT_MENU};
}

juce::PopupMenu StudioMenu::getMenuForIndex(int index, const juce::String&)
{
    juce::PopupMenu menu;
    if (index == 2)
    {
        menu.addCommandItem(&commands_, commands::PLAY_STOP);
        return menu;
    }
    if (index == 1)
    {
        menu.addCommandItem(&commands_, commands::UNDO);
        menu.addCommandItem(&commands_, commands::REDO);
        return menu;
    }
    menu.addCommandItem(&commands_, commands::NEW_PROJECT);
    menu.addCommandItem(&commands_, commands::OPEN_PROJECT);
    juce::PopupMenu recent;
    juce::RecentlyOpenedFilesList files = document_.recent(); // its items are made by a call that is not const
    files.createPopupMenuItems(recent, commands::RECENT_FIRST, true, true);
    menu.addSubMenu("Open Recent", recent, recent.getNumItems() > 0);
    menu.addSeparator();
    menu.addCommandItem(&commands_, commands::SAVE_PROJECT);
    menu.addCommandItem(&commands_, commands::SAVE_PROJECT_AS);
#if !JUCE_MAC // the application's menu has it there
    menu.addSeparator();
    menu.addCommandItem(&commands_, juce::StandardApplicationCommandIDs::quit);
#endif
    return menu;
}

void StudioMenu::menuItemSelected(int id, int)
{
    const int recent = id - commands::RECENT_FIRST;
    if (recent >= 0 && recent < document_.recent().getNumFiles())
        document_.open(document_.recent().getFile(recent));
}
} // namespace grms::ui
