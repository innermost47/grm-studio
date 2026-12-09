// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One path of a source in its room (models/source_design.hpp): the image it comes from, which names it from one
// design to the next, and what the listener hears along it.
#pragma once

#include "models/image_copy.hpp"
#include "models/path_response.hpp"

namespace grms
{
struct SourcePath
{
    ImageCopy image;
    PathResponse response;

    bool operator==(const SourcePath&) const = default;
};
} // namespace grms
