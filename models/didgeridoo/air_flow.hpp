// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The air between a player's lips: laminar (the deterministic loop the lips are solved on) or turbulent above its
// critical Reynolds number (what is heard).
#pragma once

namespace grms::didgeridoo
{
enum class AirFlow
{
    laminar,
    turbulent,
};
} // namespace grms::didgeridoo
