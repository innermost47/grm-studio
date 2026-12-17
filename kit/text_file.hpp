// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A text file saved whole or not at all: written beside the file, then put in its place, so a studio stopped while it
// saves leaves the last file as it was (a project, a Feel profile); read back whole. Every error says why
// (std::runtime_error), the path written as UTF-8.
#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace grms
{
class TextFile
{
public:
    static void save(const std::filesystem::path& path, std::string_view text)
    {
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

    static std::string load(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            throw std::runtime_error("could not open " + shown(path));
        std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        if (in.bad())
            throw std::runtime_error("could not read " + shown(path));
        return text;
    }

    // a path as UTF-8, for a message (path::string() would take the system's code page, and may fail)
    static std::string shown(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return {reinterpret_cast<const char*>(text.data()), text.size()};
    }
};
} // namespace grms
