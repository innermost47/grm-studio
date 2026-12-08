// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The audio constants of the kit (no JUCE).
#pragma once

namespace grms::audio
{
// the frames rendered at once offline, as a host's block (events still land on their exact sample)
inline constexpr int OFFLINE_BLOCK_FRAMES = 256;

// added to an energy or an amplitude before its logarithm, so that silence gives a very low level, not -inf
inline constexpr double LEVEL_FLOOR = 1e-30;

// the share of a sound's peak its onset reaches first
inline constexpr double ONSET_FRACTION = 0.1;
} // namespace grms::audio
