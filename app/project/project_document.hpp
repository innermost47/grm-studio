// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The project the studio holds (models/studio_project.hpp; Anthony, 16/12/2026): the file it was opened from or saved
// to (none: untitled), what that file holds (the project is modified when the session's differs from it), the projects
// opened last. New, open, save, save as; what would lose changes asks first (save, don't save, cancel). A project
// opens as a session does (app/audio/studio_audio.hpp): kept once its session plays it, else refused and the project
// playing kept. The file chooser and the questions are given: the studio's (a chooser of the system, a modal), or a
// test's.
#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "app/audio/studio_audio.hpp"
#include "app/preferences/studio_preferences.hpp"
#include "models/studio_project.hpp"

namespace grms::ui
{
class ProjectDocument
{
public:
    // asks `message` under `title`; `answered` gets the place of the answer in `answers`, or -1 when none is given
    using Ask = std::function<void(const juce::String& title, const juce::String& message,
                                   const juce::StringArray& answers, std::function<void(int)> answered)>;
    // a file to save to (`save`) or to open, starting near `near`; `chosen` gets it, or no file
    using Choose = std::function<void(bool save, const juce::File& near, std::function<void(const juce::File&)> chosen)>;

    // `blank`: the project a new one starts as, and the one the studio opens with (untitled)
    ProjectDocument(StudioAudio& audio, StudioPreferences& preferences, StudioProject blank, Ask ask, Choose choose);

    // what StudioAudio::on_session calls: the project opening kept when its session plays it, else refused; whether
    // a new project has just begun (New: its room to build first)
    bool session_opened();

    void create();                     // New
    void open();                       // Open...
    void open(const juce::File& file); // a recent project, or one given at launch
    // Save (Save As when untitled), Save As; `done` tells whether it was saved
    void save(std::function<void(bool)> done = {});
    void save_as(std::function<void(bool)> done = {});
    // `then`, once what would lose changes has been saved or let go (not when cancelled)
    void close_then(std::function<void()> then);

    bool modified() const;
    bool opening() const { return opening_.has_value(); }
    const juce::File& file() const { return file_; }
    // the file's name, or "Untitled"
    juce::String name() const;
    const juce::RecentlyOpenedFilesList& recent() const { return recent_; }

    // the file or the projects opened last changed (menus)
    std::function<void()> on_changed;

    // a file's path as the standard library takes it (UTF-8 on every system)
    static std::filesystem::path path_of(const juce::File& file);

private:
    bool save_to(juce::File file);
    void load(const juce::File& file);
    void begin_opening(const juce::File& file, const StudioProject& project);
    void remember(const juce::File& file);
    void forget(const juce::File& file);
    void report(const juce::String& title, const juce::String& why);
    juce::File near() const;
    void changed();

    StudioAudio& audio_;
    StudioPreferences& preferences_;
    StudioProject blank_;
    Ask ask_;
    Choose choose_;
    juce::File file_;
    StudioProject saved_;
    std::optional<std::pair<juce::File, StudioProject>> opening_;
    juce::RecentlyOpenedFilesList recent_;
};
} // namespace grms::ui
