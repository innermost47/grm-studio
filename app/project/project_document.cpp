// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/project/project_document.hpp"

#include <exception>
#include <string>

#include "constants/project.hpp"
#include "session/project/project_file.hpp"

namespace grms::ui
{
namespace
{
constexpr int SAVE = 0, DISCARD = 1; // the answers to "save the changes?", then Cancel
} // namespace

ProjectDocument::ProjectDocument(StudioAudio& audio, StudioPreferences& preferences, StudioProject blank, Ask ask,
                                 Choose choose)
    : audio_(audio), preferences_(preferences), blank_(std::move(blank)), ask_(std::move(ask)),
      choose_(std::move(choose)), saved_(blank_)
{
    recent_.setMaxNumberOfItems(project::RECENT_MAX);
    recent_.restoreFromString(preferences_.recent_projects());
}

std::filesystem::path ProjectDocument::path_of(const juce::File& file)
{
    const juce::String full = file.getFullPathName();
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(full.toRawUTF8())));
}

juce::String ProjectDocument::name() const
{
    return file_ == juce::File() ? juce::String(project::UNTITLED) : file_.getFileNameWithoutExtension();
}

bool ProjectDocument::modified() const
{
    const StudioSession* session = audio_.session();
    return !opening_ && session != nullptr && session->setup().project != saved_;
}

bool ProjectDocument::session_opened()
{
    if (!opening_)
        return false;
    auto [file, project] = std::move(*opening_);
    opening_.reset();
    const StudioSession* session = audio_.session();
    if (session == nullptr || session->setup().project != project)
    {
        report("The project could not open", audio_.status());
        return false;
    }
    file_ = file;
    saved_ = std::move(project);
    if (file_ != juce::File())
        remember(file_);
    changed();
    return file_ == juce::File();
}

void ProjectDocument::create()
{
    close_then([this] { begin_opening({}, blank_); });
}

void ProjectDocument::open()
{
    close_then([this] {
        choose_(false, near(), [this](const juce::File& chosen) {
            if (chosen != juce::File())
                load(chosen);
        });
    });
}

void ProjectDocument::open(const juce::File& file)
{
    close_then([this, file] { load(file); });
}

void ProjectDocument::save(std::function<void(bool)> done)
{
    if (file_ == juce::File())
    {
        save_as(std::move(done));
        return;
    }
    const bool saved = save_to(file_);
    if (done)
        done(saved);
}

void ProjectDocument::save_as(std::function<void(bool)> done)
{
    const juce::File start = file_ != juce::File() ? file_ : near().getChildFile(name() + project::EXTENSION);
    choose_(true, start, [this, done = std::move(done)](const juce::File& chosen) {
        const bool saved = chosen != juce::File() && save_to(chosen);
        if (done)
            done(saved);
    });
}

void ProjectDocument::close_then(std::function<void()> then)
{
    if (!modified())
    {
        then();
        return;
    }
    ask_("Save the changes?", "\"" + name() + "\" has changes that are not saved: they are lost unless it is.",
         {"Save", "Don't save", "Cancel"}, [this, then = std::move(then)](int answer) {
             if (answer == DISCARD)
                 then();
             else if (answer == SAVE)
                 save([then](bool saved) {
                     if (saved)
                         then();
                 });
         });
}

bool ProjectDocument::save_to(juce::File file)
{
    const StudioSession* session = audio_.session();
    if (session == nullptr)
        return false;
    if (!file.hasFileExtension(project::EXTENSION))
        file = file.withFileExtension(project::EXTENSION);
    const StudioProject project = session->setup().project;
    try
    {
        ProjectFile::save(path_of(file), project);
    }
    catch (const std::exception& e)
    {
        report("The project could not be saved", juce::String::fromUTF8(e.what()));
        return false;
    }
    file_ = file;
    saved_ = project;
    remember(file_);
    changed();
    return true;
}

void ProjectDocument::load(const juce::File& file)
{
    StudioProject project;
    try
    {
        project = ProjectFile::load(path_of(file));
    }
    catch (const std::exception& e)
    {
        if (!file.existsAsFile())
            forget(file);
        report("The project could not open", juce::String::fromUTF8(e.what()));
        return;
    }
    begin_opening(file, project);
}

void ProjectDocument::begin_opening(const juce::File& file, const StudioProject& project)
{
    opening_.emplace(file, project);
    try
    {
        audio_.open_project(project); // without a device, session_opened() has already run
    }
    catch (const std::exception& e)
    {
        opening_.reset();
        report("The project could not open", juce::String::fromUTF8(e.what()));
    }
}

void ProjectDocument::remember(const juce::File& file)
{
    recent_.addFile(file);
    preferences_.set_recent_projects(recent_.toString());
}

void ProjectDocument::forget(const juce::File& file)
{
    recent_.removeFile(file);
    preferences_.set_recent_projects(recent_.toString());
    changed();
}

void ProjectDocument::report(const juce::String& title, const juce::String& why)
{
    ask_(title, why, {"OK"}, [](int) {});
}

juce::File ProjectDocument::near() const
{
    if (file_ != juce::File())
        return file_.getParentDirectory();
    if (recent_.getNumFiles() > 0)
        return recent_.getFile(0).getParentDirectory();
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
}

void ProjectDocument::changed()
{
    if (on_changed)
        on_changed();
}
} // namespace grms::ui
