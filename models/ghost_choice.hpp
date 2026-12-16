// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Whether the roll of an instrument shows another's notes (Anthony, 16/12/2026): as near as it stands (the default,
// session/parts/ghost_choices.hpp), or as the composer ticked it, shown or hidden.
#pragma once

namespace grms
{
enum class GhostChoice
{
    nearby,
    shown,
    hidden
};
} // namespace grms
