// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A header written by a tool when the studio is built (what depends only on compiled-in data is solved then, never
// when the studio starts): constants in a namespace, every double exact (hexadecimal). It is written to disk only
// when its text changes, so that rebuilding the tool does not recompile everything that includes it.
#pragma once

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "models/measured.hpp"

namespace grms
{
class GeneratedHeader
{
public:
    // the tool that writes it, what it holds, the namespace of its constants
    GeneratedHeader(std::string tool, std::string description, std::string name_space)
        : tool_(std::move(tool)), description_(std::move(description)), namespace_(std::move(name_space))
    {
    }

    const std::string& tool() const { return tool_; }

    void add(const std::string& name, double value, const std::string& comment)
    {
        body_ += "inline constexpr double " + name + " = " + literal(value) + ";" + end_of_line(comment);
    }

    void add(const std::string& name, const Measured& measured, const std::string& comment)
    {
        body_ += "inline constexpr grms::Measured " + name + "{" + literal(measured.value) + ", " +
                 literal(measured.spread) + "};" + end_of_line(comment);
    }

    void add(const std::string& name, std::span<const double> values, const std::string& comment)
    {
        std::string items;
        for (const double value : values)
            items += (items.empty() ? "" : ", ") + literal(value);
        body_ += "inline constexpr std::array<double, " + std::to_string(values.size()) + "> " + name + "{{" + items +
                 "}};" + end_of_line(comment);
    }

    std::string text() const
    {
        return "// Written by " + tool_ + " when GRM Studio is built: " + description_ +
               ". Every double is exact. Do not edit.\n"
               "#pragma once\n\n#include <array>\n\n#include \"models/measured.hpp\"\n\nnamespace " +
               namespace_ + "\n{\n" + body_ + "} // namespace " + namespace_ + "\n";
    }

    // writes the header unless it already holds this text; true when written. Throws when it cannot be written.
    bool write(const std::filesystem::path& path) const
    {
        const std::string wanted = text();
        if (read(path) == wanted)
            return false;
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << wanted;
        out.close();
        if (!out)
            throw std::runtime_error("cannot write " + path.string());
        return true;
    }

private:
    // a double as a C++ literal that gives back exactly the same double
    static std::string literal(double value)
    {
        if (!std::isfinite(value))
            throw std::domain_error("a generated constant must be finite");
        char text[64];
        std::snprintf(text, sizeof text, "%a", value);
        return text;
    }

    static std::string end_of_line(const std::string& comment)
    {
        return comment.empty() ? "\n" : " // " + comment + "\n";
    }

    static std::string read(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    std::string tool_;
    std::string description_;
    std::string namespace_;
    std::string body_;
};
} // namespace grms
