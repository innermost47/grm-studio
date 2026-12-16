// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The session's sizes on the audio thread (session/audio_graph.hpp): fixed, so that nothing is allocated there.
// Choices, not measurements.
#pragma once

#include <cstddef>

#include "models/pose.hpp"
#include "models/vector3.hpp"

namespace grms::session
{
// the threads that send gestures, each through its own queue: the message thread, a MIDI input
inline constexpr std::size_t GESTURE_PRODUCERS = 2;
// gestures waiting for the audio thread: a MIDI keyboard played fast sends a few dozen in a block
inline constexpr std::size_t GESTURE_CAPACITY = 1024;
// gestures played in one block at most; the others wait for the next block
inline constexpr std::size_t GESTURES_PER_BLOCK = 256;
// what one player's hands did, waiting for the interface (models/played_touch.hpp): a frame's worth and more; past it,
// the newest are not told (nothing else changes)
inline constexpr std::size_t PLAYED_TOUCHES = 256;
// the points one instrument radiates from at most (a hand pan: 17)
inline constexpr std::size_t MAX_INSTRUMENT_POINTS = 64;

// ---- the studio's settings, until the user sets them (models/studio_setup.hpp)
// half of each block to the room, the rest to the instruments and everything else (docs/real-time-budget.md)
inline constexpr double SCENE_SHARE_DEFAULT = 0.5;
// the scene's paths at most, whatever the time given: more than the machine measured affords
inline constexpr std::size_t PATH_BUDGET_DEFAULT = 2048;
// the threads the audio thread shares the room with at most: beyond eight, nothing gained (docs/real-time-budget.md)
inline constexpr std::size_t THREADS_MAX = 8;

// ---- the first session: the 8 m studio of GRM Monolith's sizes (8 x 6 x 2.8 m), the listener seated near its
// front wall facing the back one, a seated player 2 m ahead of them, a little to their left, facing them, a hand pan
// on their lap (session/players/stand_installer.hpp)
inline constexpr const char* FIRST_ROOM_NAME = "Studio";
inline constexpr Vector3 FIRST_ROOM_SIZE{8.0, 6.0, 2.8};
inline constexpr Pose FIRST_LISTENER{{6.0, 3.0, 1.2}, 180.0};
inline constexpr Pose FIRST_PLAYER{{4.0, 3.4, 0.0}, 0.0};

// m on the floor from a player within which another's instrument is shown on their roll at first
// (session/parts/ghost_choices.hpp): the far bound of the close phase of social distance, 4 to 7 feet, where people
// work together (E. T. Hall, The Hidden Dimension, 1966, ch. X). A choice: the composer ticks the others
inline constexpr double NEARBY = 2.1;
} // namespace grms::session
