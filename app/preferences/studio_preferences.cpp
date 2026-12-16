// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/preferences/studio_preferences.hpp"

#include "constants/ui/preferences.hpp"

namespace grms::ui
{
namespace
{
juce::PropertiesFile::Options file_options()
{
    juce::PropertiesFile::Options options;
    options.applicationName = preferences::APPLICATION_NAME;
    options.folderName = preferences::FOLDER_NAME;
    options.filenameSuffix = preferences::FILE_SUFFIX;
    options.osxLibrarySubFolder = preferences::MAC_LIBRARY_FOLDER;
    return options;
}
} // namespace

StudioPreferences::StudioPreferences(const juce::File& file) : file_(file, file_options()) {}

juce::File StudioPreferences::user_file() { return file_options().getDefaultFile(); }

juce::String StudioPreferences::window_state() { return file_.getValue(preferences::WINDOW_STATE); }

void StudioPreferences::set_window_state(const juce::String& state)
{
    file_.setValue(preferences::WINDOW_STATE, state);
    file_.saveIfNeeded();
}

int StudioPreferences::conductor_height() { return file_.getIntValue(preferences::CONDUCTOR_HEIGHT, 0); }

void StudioPreferences::set_conductor_height(int height)
{
    file_.setValue(preferences::CONDUCTOR_HEIGHT, height);
    file_.saveIfNeeded();
}

juce::String StudioPreferences::recent_projects() { return file_.getValue(preferences::RECENT_PROJECTS); }

void StudioPreferences::set_recent_projects(const juce::String& recent)
{
    file_.setValue(preferences::RECENT_PROJECTS, recent);
    file_.saveIfNeeded();
}
} // namespace grms::ui
