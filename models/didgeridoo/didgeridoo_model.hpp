// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo solved, ready for the audio thread: its bore as free modes (what the lips meet, what leaves the open
// end), how long it is, from the mouth to the open end along its axis, and the area of its open end.
#pragma once

#include "models/bore_response.hpp"

namespace grms::didgeridoo
{
struct DidgeridooModel
{
    BoreResponse bore;
    double length = 0.0;   // m
    double end_area = 0.0; // m2
};
} // namespace grms::didgeridoo
