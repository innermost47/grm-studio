// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where an instrument rests on or before its player's body (session/players/stand_installer.hpp): grown with the
// catalogue, each place with the dimensions of the body that set it (constants/body.hpp).
#pragma once

namespace grms
{
enum class BodyPlace
{
    lap,        // on the thighs of a seated player, against their belly (a stand of that height beside them)
    before_hips // on a stand before a standing player, at the height of their hips, against their belly
};
} // namespace grms
