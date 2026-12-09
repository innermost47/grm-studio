// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's late reverberation: GRM Monolith's feedback delay network (its constants, measured against its tests on
// 08-09/12/2026), heard through the listener's head. Sources:
//   [JC91]  J.-M. Jot, A. Chaigne, "Digital delay networks for designing artificial reverberators", AES 90th Conv.,
//           1991: each delay loses -60 L / (fs T60) dB per pass.
//   [SL61]  M. R. Schroeder, B. F. Logan, "Colorless artificial reverberation", J. Audio Eng. Soc. 9, pp. 192-197,
//           1961 (as given by J. O. Smith, Physical Audio Signal Processing, "Mode Density Requirement").
//   [D97]   J. Dattorro, "Effect Design Part 1", J. Audio Eng. Soc. 45(9), 1997, sect. 1.3.1, Fig. 1, Table 1.
//   [VR19]  V. Valimaki, J. Ramo, "Neurally controlled graphic equalizer", IEEE/ACM TASLP 27(12), 2019, eq. 2-10
//           (the accurate cascade graphic equalizer of Valimaki & Liski 2017).
//   [PVS19] K. Prawda, V. Valimaki, S. J. Schlecht, "Improved reverberation time control for feedback delay
//           networks", DAFx 2019: dense design grid, high shelf, T60-relative weighting.
//   [DS25]  G. Dal Santo et al., EURASIP J. Audio Speech Music Process. 2025; S. J. Schlecht, E. A. P. Habets,
//           "Scattering in feedback delay networks", 2020: with fewer than about 16 lines the tail sounds grainy.
//   [F20]   Fagerstrom et al., DAFx 2020: lines shorter than the free path ring metallic.
//   [MF09]  F. Menzer, C. Faller, "Binaural reverberation using a modified Jot reverberator with frequency-dependent
//           interaural coherence matching", AES 126th Conv., 2009, paper 7765.
#pragma once

#include <array>
#include <cstddef>

#include "models/vector3.hpp"

namespace grms::room_tail
{
// ---- the network [DS25]
inline constexpr std::size_t LINES = 16;
inline constexpr double INPUT_GAIN = 0.25; // 1 / sqrt(LINES): the input's energy split evenly over the lines
static_assert(LINES == 16, "INPUT_GAIN and the fast Hadamard transform assume 16 lines");
// each line stands for a free path between two walls: lengths average the mean free path 4V/S, spread geometrically
// over this ratio, longest over shortest [F20]
inline constexpr double LINE_SPAN = 3.0;
inline constexpr std::size_t LINE_MARGIN = 4; // samples beyond the longest line: interpolation, prime search
// the two outputs r1, r2 of [MF09]: the input signs times two Walsh rows, orthogonal and of equal norm (sect. 4)
inline constexpr std::size_t FIRST_OUTPUT_ROW = 1;
inline constexpr std::size_t SECOND_OUTPUT_ROW = 2;

// ---- input diffusion: four Schroeder all-passes [D97] (delays at 29 761 Hz; input diffusion 1 = 0.750, 2 = 0.625)
inline constexpr std::size_t DIFFUSERS = 4;
inline constexpr double DIFFUSER_REFERENCE_RATE = 29761.0; // Hz
inline constexpr std::array<double, DIFFUSERS> DIFFUSER_DELAYS{142.0, 107.0, 379.0, 277.0}; // samples at that rate
inline constexpr std::array<double, DIFFUSERS> DIFFUSER_GAINS{0.750, 0.750, 0.625, 0.625};
// [D97]'s diffusers ring about 0.2 s, made for a long plate: each one's own decay is held to this share of the room's
// shortest reverberation time (Monolith, RoomReverbTime test, 08/12/2026: 0.16-0.21 s for 0.05 s in a dead 2 m room)
inline constexpr double DIFFUSER_DECAY_SHARE = 0.25;

// ---- modal density: the delays of the loops sum to 0.15 T60 fs [SL61]; each line's decay all-pass adds what the
// lines miss, as dense echoes ([D97], the tank's decay diffusers)
inline constexpr double MODAL_DENSITY_SECONDS = 0.15;
inline constexpr double DECAY_DIFFUSER_GAIN = 0.50;                  // [D97] "decay diffusion 2"
inline constexpr double DECAY_DIFFUSER_MIN_RATIO = 672.0 / 4453.0;   // [D97] decay diffuser 1 over its line
inline constexpr double DECAY_DIFFUSER_MIN_LENGTH = 1.0;             // samples: never a delay-free feedback

// ---- glides, so the solver may change a room while it plays (Monolith's)
inline constexpr double LINE_LENGTH_SMOOTHING = 0.0005;
inline constexpr double LOSS_SMOOTHING = 0.001;
inline constexpr double MIN_SMOOTHED_LENGTH = 64.0; // samples

// ---- stability: the loop gain per pass stays this far below one at every frequency, checked on a dense grid
// (Monolith, 08/12/2026: -0.131 dB capped the live 2 m room's reverberation 10 % short)
inline constexpr double MAX_LOOP_GAIN_DB = -0.01;
inline constexpr std::size_t STABILITY_CHECK_POINTS = 1024; // log-spaced, 10 Hz to Nyquist
inline constexpr double STABILITY_LOWEST = 10.0;            // Hz
inline constexpr double STABILITY_TOP_SHARE_OF_NYQUIST = 0.99;

// ---- the loss's bands [JC91] [VR19]: one band filter per octave, then a high shelf [PVS19]
inline constexpr std::size_t BANDS = 10;
inline constexpr std::array<double, BANDS> BAND_CENTRES{31.25, 62.5, 125.0, 250.0, 500.0,
                                                        1000.0, 2000.0, 4000.0, 8000.0, 16000.0}; // Hz
inline constexpr std::array<double, BANDS> BAND_WIDTH_RATIOS{1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.395, 1.170, 0.760};
inline constexpr double EDGE_GAIN_PROPORTION = 0.30; // [VR19] c: a band's share of its dB gain at its neighbours
inline constexpr double PROTOTYPE_GAIN_DB = 17.0;    // [VR19]
// the first estimate is accurate to about 1 dB, Gauss-Newton steps bring every line within 3 % of its T60 (Monolith,
// GraphicEqualizer test, 09/12/2026)
inline constexpr std::size_t EQ_ITERATIONS = 10;
inline constexpr std::size_t POINTS_PER_OCTAVE = 6;  // [PVS19] dense grid
inline constexpr std::size_t POINTS_ABOVE_TOP = 2;   // a third of an octave above 16 kHz, held below the ceiling
// and a third of an octave below 31.25 Hz, down to the threshold of hearing: without them nothing holds the response
// there, and a room whose reverberation time changes fast above 125 Hz (absorbers) missed its T60 by 14-18 % at
// 24 Hz (09/12/2026, test graphic_equalizer)
inline constexpr std::size_t POINTS_BELOW_BOTTOM = 2;
inline constexpr std::size_t EQ_SECTIONS = BANDS + 1;
inline constexpr double SHELF_CROSSOVER = 20200.0;   // Hz, found experimentally by [PVS19] sect. 2.2
inline constexpr std::size_t DESIGN_POINTS =
    POINTS_BELOW_BOTTOM + (BANDS - 1) * POINTS_PER_OCTAVE + 1 + POINTS_ABOVE_TOP;
// a one-pole low-pass per delay takes the air's steep high-frequency slope, fitted between these bands [JC91]; the
// equalizer corrects the rest (Monolith, 08/12/2026: alone, its 0.1 dB of error was 28 % of a live room's bass T60)
inline constexpr std::size_t LOWPASS_LOW_BAND = 2;  // 125 Hz
inline constexpr std::size_t LOWPASS_HIGH_BAND = 8; // 8 kHz
// what enters the network is shaped by the room (models/tail_shape.hpp) over up to ~90 dB (a small dead room's bass
// against its treble at the mixing time, a large room's air at the top): split into stages spanning at most this
// much each, the +-12 dB within which the accurate cascade graphic equalizer meets its command gains (Valimaki &
// Liski 2017, via [VR19]; test graphic_equalizer); what lies further below the loudest is held there, unheard
inline constexpr double SHAPE_STAGE_SPAN_DB = 24.0;
inline constexpr std::size_t MAX_SHAPE_STAGES = 4;
// a delay's loss is designed again with its filter's group delay this many times (scene/room/tail_losses.hpp)
inline constexpr std::size_t GROUP_DELAY_ROUNDS = 3;

// ---- memory: the network is allocated once for the largest room it may become (Monolith's 50 m room) at the least
// absorbing material (constants/room_materials.hpp: none absorbs less, test room_materials)
inline constexpr Vector3 LARGEST_ROOM{50.0, 37.5, 17.5}; // m
inline constexpr double LEAST_ABSORPTION = 0.01;

// ---- the network's own level, measured by the solver on its impulse response: from the input's entry into the
// lines until the slowest band has decayed this many times its reverberation time (90 dB)
inline constexpr double CALIBRATION_LENGTH_IN_REVERB_TIMES = 1.5;
} // namespace grms::room_tail
