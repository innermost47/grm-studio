// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's menus (in the window, in the system's bar on macOS): File, Edit and Transport, their commands with their
// shortcuts (the command manager's, app/studio_application.hpp), and the projects opened last
// (app/project/project_document.hpp).
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/project/project_document.hpp"

namespace grms::ui
{
class StudioMenu : public juce::MenuBarModel
{
public:
    StudioMenu(juce::ApplicationCommandManager& commands, ProjectDocument& document);

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int index, const juce::String& name) override;
    void menuItemSelected(int id, int index) override;

private:
    juce::ApplicationCommandManager& commands_;
    ProjectDocument& document_;
};
} // namespace grms::ui
