// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A place offered to start from (constants/places.hpp): its name, what it is for, its size and how it is finished.
#pragma once

#include <string_view>

#include "models/room_finish.hpp"
#include "models/vector3.hpp"

namespace grms
{
struct PlacePreset
{
    std::string_view name;
    std::string_view purpose;
    Vector3 size; // m
    RoomFinish finish = RoomFinish::studio;
};
} // namespace grms
