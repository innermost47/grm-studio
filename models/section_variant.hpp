// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

namespace grms
{
// one variant of a section (models/section.hpp): the part each instrument plays in it, an index in its parts, or
// Section::NO_PART
struct SectionVariant
{
    std::vector<int> parts;

    bool operator==(const SectionVariant&) const = default;
};
} // namespace grms
