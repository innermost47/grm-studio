// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project's file (constants/project.hpp): JSON a person can read, saying what it is and the version of its form, then
// the project (session/project/project_json.hpp). Saved whole or not at all: written beside the file, then put in its
// place, so a studio stopped while it saves leaves the last file as it was. A file of a newer form, or of something
// else, is refused rather than half read; every error says why (std::runtime_error).
#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "constants/project.hpp"
#include "kit/json_text.hpp"
#include "kit/json_value.hpp"
#include "models/studio_project.hpp"
#include "session/project/project_json.hpp"

namespace grms
{
class ProjectFile
{
public:
    static std::string write(const StudioProject& project)
    {
        return JsonText::write(JsonValue::object()
                                   .set("format", JsonValue::of(std::string(project::FORMAT)))
                                   .set("version", JsonValue::of(static_cast<double>(project::VERSION)))
                                   .set("project", ProjectJson::of(project)));
    }

    static StudioProject read(std::string_view text)
    {
        const JsonValue file = JsonText::parse(text);
        if (file.kind() != JsonValue::Kind::object || file.find("format") == nullptr ||
            file.at("format").kind() != JsonValue::Kind::text || file.at("format").as_text() != project::FORMAT)
            throw JsonError("not a GRM Studio project");
        const JsonValue* version = file.find("version");
        if (version == nullptr || version->kind() != JsonValue::Kind::number || version->as_number() < 1.0)
            throw JsonError("a project with no version");
        if (version->as_number() > project::VERSION)
            throw JsonError("a project saved by a newer GRM Studio (its form " +
                            std::to_string(static_cast<long long>(version->as_number())) + ", this studio reads " +
                            std::to_string(project::VERSION) + ")");
        return ProjectJson::project(file.at("project"));
    }

    static void save(const std::filesystem::path& path, const StudioProject& project)
    {
        const std::string text = write(project);
        std::filesystem::path beside = path;
        beside += ".saving";
        {
            std::ofstream out(beside, std::ios::binary | std::ios::trunc);
            out.write(text.data(), static_cast<std::streamsize>(text.size()));
            out.close();
            if (!out)
                throw std::runtime_error("could not write " + shown(beside));
        }
        std::error_code error;
        std::filesystem::rename(beside, path, error);
        if (error)
        {
            std::filesystem::remove(beside, error);
            throw std::runtime_error("could not save " + shown(path));
        }
    }

    static StudioProject load(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            throw std::runtime_error("could not open " + shown(path));
        const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        if (in.bad())
            throw std::runtime_error("could not read " + shown(path));
        return read(text);
    }

    // a path as UTF-8, for a message (path::string() would take the system's code page, and may fail)
    static std::string shown(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return {reinterpret_cast<const char*>(text.data()), text.size()};
    }
};
} // namespace grms
