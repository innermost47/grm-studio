// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project's file (constants/project.hpp): JSON a person can read, saying what it is and the version of its form, then
// the project (session/project/project_json.hpp), in a GRM Studio envelope (kit/json_envelope.hpp). Saved whole or not
// at all (kit/text_file.hpp). A file of a newer form, or of something else, is refused rather than half read; every
// error says why (std::runtime_error).
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "constants/project.hpp"
#include "kit/json_envelope.hpp"
#include "kit/text_file.hpp"
#include "models/studio_project.hpp"
#include "session/project/project_json.hpp"

namespace grms
{
class ProjectFile
{
public:
    static std::string write(const StudioProject& project)
    {
        return JsonEnvelope::write(project::FORMAT, project::VERSION, "project", ProjectJson::of(project));
    }

    static StudioProject read(std::string_view text)
    {
        return ProjectJson::project(JsonEnvelope::read(text, project::FORMAT, project::VERSION, "project", "project"));
    }

    static void save(const std::filesystem::path& path, const StudioProject& project)
    {
        TextFile::save(path, write(project));
    }

    static StudioProject load(const std::filesystem::path& path) { return read(TextFile::load(path)); }
};
} // namespace grms
