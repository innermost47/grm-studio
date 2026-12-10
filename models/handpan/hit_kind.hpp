// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// what a hit drawn on the roll does (GRM Hand Pan): a strike; a strike whose finger stays on the field (a muted note);
// a harmonic, both hands on the field: a finger laid towards one sweet spot while the other hand strikes another (the
// fifth: laid towards 'O', struck on 'P'; the octave: laid towards 'P', struck on 'O'), wherever the hit is drawn
enum class HitKind
{
    strike,
    muted,
    harmonic_fifth,
    harmonic_octave
};
} // namespace grms::handpan
