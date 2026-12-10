// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// what a finger (a hand, a pick...) does to the body it touches: strikes it, lays itself on it and damps it until
// lifted, or lifts what lay there; or the player's expression changes (a keyboard's wheels) and the fingers held on
// the instrument follow it
enum class TouchKind
{
    strike,
    rest,
    lift,
    move
};
} // namespace grms
