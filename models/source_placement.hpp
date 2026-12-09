// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A source in the scene (models/scene_request.hpp): where it stands and faces, and how it radiates. The directivity is
// shared, not copied: two placements radiate alike when they hold the same one.
#pragma once

#include <memory>

#include "models/pose.hpp"

namespace grms
{
class Directivity;

struct SourcePlacement
{
    Pose pose;
    std::shared_ptr<const Directivity> directivity;

    bool operator==(const SourcePlacement&) const = default;
};
} // namespace grms
