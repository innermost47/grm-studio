// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a room surface is built from: its random-incidence absorption coefficient in each octave band of the published
// tables (constants/room_materials.hpp). Only the first `measured_bands` are measured.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "constants/rooms.hpp"

namespace grms
{
struct SurfaceMaterial
{
    std::string_view name;
    std::string_view description; // as the source describes the measured sample
    std::array<double, rooms::TABLE_BANDS> absorption{};
    std::size_t measured_bands = rooms::TABLE_BANDS;
};
} // namespace grms
