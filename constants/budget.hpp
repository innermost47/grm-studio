// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The constants of the real-time budget (ticket 10, docs/real-time-budget.md): how the studio measures the machine it
// runs on at start-up (scene/cost_probe.hpp). Choices, not measurements: long enough for medians known to a fraction
// of a percent, short enough to go unnoticed (about half a second on one thread, a second on eight).
#pragma once

#include <array>
#include <cstddef>
#include <utility>

namespace grms::budget
{
// the small scenes the cost network is solved from (sources, paths each), after the tail alone: two counts of paths
// for one source, and two sources (docs/real-time-budget.md, lot 2d: they predict scenes sixteen times larger to 2 %)
inline constexpr std::array<std::pair<std::size_t, std::size_t>, 4> PROBE_SCENES{{{1, 1}, {1, 8}, {1, 32}, {2, 16}}};

// the paths each source of the threads' scene carries: two sources per thread, so that each takes a share
inline constexpr std::size_t PROBE_PARALLEL_PATHS = 16;
inline constexpr std::size_t PROBE_PARALLEL_SOURCES_PER_THREAD = 2;

// where the probe's source and listener stand, as shares of the room's length, width and height
inline constexpr std::array<double, 3> PROBE_SOURCE_PLACE{0.3, 0.5, 0.4};
inline constexpr std::array<double, 3> PROBE_LISTENER_PLACE{0.55, 0.5, 0.5};
// the probe's scenes always move, as one does while the listener drags their head: every block brings a design of the
// head turned by this much from the last, so each path crossfades all the time (ticket 13: a still scene measured,
// a moving one went past the block)
inline constexpr double PROBE_TURN_DEGREES = 3.0;

// of work before anything is timed: a processor at rest takes a while to reach its working speed
inline constexpr double PROBE_SPIN_UP_SECONDS = 0.15;

// of sound before timing a scene: its paths faded in (scene::PATH_FADE_SECONDS), its tail filled
inline constexpr double PROBE_WARMUP_SECONDS = 0.05;

// each scene timed for at least this long and this many blocks: enough for a 99th percentile that is not the
// slowest block alone
inline constexpr double PROBE_SECONDS = 0.06;
inline constexpr std::size_t PROBE_MIN_RUNS = 200;

// the blocks of the threads' scene, each at its time (a block's real time each: 0.27 s at 48 kHz, 128 samples)
inline constexpr std::size_t PROBE_PACED_RUNS = 100;
} // namespace grms::budget
