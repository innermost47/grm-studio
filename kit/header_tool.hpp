// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The main of every tool the build runs to solve constants (cmake/build_solvers.cmake): it fills a generated header
// and writes it to the path the build gives. Usage: <tool> <header to write>
#pragma once

#include <cstdio>
#include <exception>

#include "kit/generated_header.hpp"

namespace grms
{
// fill: adds the solved constants to the header; throws when they cannot be solved (the build then fails)
template <class Fill>
int run_header_tool(int argc, char** argv, GeneratedHeader header, Fill&& fill)
{
    if (argc != 2)
    {
        std::fprintf(stderr, "usage: %s <header to write>\n", header.tool().c_str());
        return 2;
    }
    try
    {
        fill(header);
        if (header.write(argv[1]))
            std::printf("%s: wrote %s\n", header.tool().c_str(), argv[1]);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "%s: %s\n", header.tool().c_str(), error.what());
        return 1;
    }
}
} // namespace grms
