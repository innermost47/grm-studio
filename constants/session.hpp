// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The session's sizes on the audio thread (session/audio_graph.hpp): fixed, so that nothing is allocated there.
// Choices, not measurements.
#pragma once

#include <cstddef>

namespace grms::session
{
// notes waiting for the audio thread: a MIDI keyboard played fast sends a few dozen in a block
inline constexpr std::size_t EVENT_CAPACITY = 1024;
// notes played in one block at most; the others wait for the next block
inline constexpr std::size_t EVENTS_PER_BLOCK = 256;
// the points one instrument radiates from at most (a hand pan: 17)
inline constexpr std::size_t MAX_INSTRUMENT_POINTS = 64;

// ---- the studio's settings, until the user sets them (models/studio_setup.hpp)
// half of each block to the room, the rest to the instruments and everything else (docs/real-time-budget.md)
inline constexpr double SCENE_SHARE_DEFAULT = 0.5;
// the scene's paths at most, whatever the time given: more than the machine measured affords
inline constexpr std::size_t PATH_BUDGET_DEFAULT = 2048;
} // namespace grms::session
