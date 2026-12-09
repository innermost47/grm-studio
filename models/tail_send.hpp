// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a source sends into its room's network (scene/room/tail_send_design.hpp): delayed so that the tail takes over
// at the mixing time, shaped by the power it radiates over the sphere, band by band (an absorption filter).
#pragma once

#include "models/absorption_settings.hpp"

namespace grms
{
struct TailSend
{
    double delay = 0.0; // samples
    AbsorptionSettings shape;

    bool operator==(const TailSend&) const = default;
};
} // namespace grms
