// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// how an instrument takes a limb: it strikes now and then (the limb is free between, and travels to other instruments
// of the stand), or it holds it for as long as it plays (a shaker shaken, lips on a didjeridoo, a foot on a pedal)
enum class LimbUse
{
    strikes,
    holds
};

// which side of the player a demand takes first: their strong side (a kick pedal), or their weak one (a shaker,
// while the strong hand plays)
enum class Side
{
    strong,
    weak
};
} // namespace grms
