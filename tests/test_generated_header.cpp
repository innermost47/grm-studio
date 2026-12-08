// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A generated header holds its constants exactly and is not rewritten when its text has not changed.
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>

#include "kit/generated_header.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

void check_text(test::TestReport& report)
{
    GeneratedHeader header("tool", "what it holds", "grms::solved");
    header.add("TWO", 2.0, "a comment");
    header.add("THIRD", Measured{1.0 / 3.0, 0.1}, "");
    const std::array<double, 2> pair{0.5, -1.0};
    header.add("PAIR", pair, "two values");
    const std::string text = header.text();
    report.expect(contains(text, "#pragma once") && contains(text, "namespace grms::solved\n{"),
                  "the header opens its namespace once");
    report.expect(contains(text, "Do not edit") && contains(text, "Written by tool"), "the header says who wrote it");
    report.expect(contains(text, "inline constexpr double TWO = 0x1") && contains(text, "// a comment"),
                  "a double is written in hexadecimal, with its comment");
    report.expect(contains(text, "inline constexpr grms::Measured THIRD{"), "a Measured is written as a Measured");
    report.expect(contains(text, "std::array<double, 2> PAIR{{"), "an array is written with its size");

    // the hexadecimal literal reads back as exactly the same double
    char literal[64];
    std::snprintf(literal, sizeof literal, "%a", 1.0 / 3.0);
    report.expect(std::strtod(literal, nullptr) == 1.0 / 3.0 && contains(text, literal),
                  "the literal gives back the exact double");

    bool refused = false;
    try
    {
        header.add("WRONG", std::numeric_limits<double>::quiet_NaN(), "");
    }
    catch (const std::domain_error&)
    {
        refused = true;
    }
    report.expect(refused, "a constant that is not finite is refused");
}

void check_write(test::TestReport& report)
{
    const auto path = std::filesystem::temp_directory_path() / "grms_test_generated_header.hpp";
    std::filesystem::remove(path);
    GeneratedHeader header("tool", "what it holds", "grms::solved");
    header.add("ONE", 1.0, "");
    report.expect(header.write(path), "a new header is written");
    report.expect(!header.write(path), "the same text is not written again");
    header.add("TWO", 2.0, "");
    report.expect(header.write(path), "a changed text is written");
    std::filesystem::remove(path);
}
} // namespace

int main()
{
    test::TestReport report("generated_header");
    check_text(report);
    check_write(report);
    return report.finish();
}
