// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The body of a handpan: its shells and the air inside, each value with its source and its spread. Sources:
//   [RS07]  F. Rohner, S. Schaerer, "History, development and tuning of the HANG", Proc. ISMA 2007, Barcelona.
//   [WMR08] D. Wessel, A. Morrison, T. D. Rossing, "Sound of the HANG", Proc. Mtgs. Acoust. 4, 035002 (2008),
//           doi:10.1121/1.3068630.
//   [PB]    PANArt, "Hang" book (English, 2011), section "Helmholtz resonance",
//           https://panart.ch/files/documents/PANArt_Buch_EN_110522.pdf
//   [PU]    PANArt, Hang Urgu product page: "a height of 24 cm, a diameter of 52 cm",
//           https://panart.ch/en/instruments/hang-urgu
//   [Dz]    M. Dziwak, "Sound of the handpan: analysis and synthesis", MSc Acoustics, Musical Acoustics module,
//           University of Salford, https://www.sonoresacoustics.be/portfolio/handpan, Table 1: the axes of the
//           note fields "measured from the handpan under study" (an F minor hand pan, its ding F3)
//   [US19]  US patent 10,373,594 B1, "Hand pan tongue drum" (2019), https://patents.google.com/patent/US10373594B1/en:
//           dimples "approximately 1 to 2 inches" across
// The steel is structural steel (constants/materials.hpp): PANArt's nitrided sheet has a "high Young's modulus"
// [RS07] with no figure given.
#pragma once

#include <array>
#include <cstddef>
#include <numbers>

#include "models/handpan/measured_field_axes.hpp"
#include "models/measured.hpp"

namespace grms::handpan
{
// ---- the shell [RS07]: "the playing surface of the ding shell (50 cm diameter with uniform thickness of
// 0.91-0.95 mm)"; the spread is half the range
inline constexpr Measured SHELL_THICKNESS{0.93e-3, 0.0215}; // m
inline constexpr double SHELL_THICKNESS_MIN = 0.91e-3;      // m
inline constexpr double SHELL_THICKNESS_MAX = 0.95e-3;      // m
inline constexpr double DING_SHELL_DIAMETER = 0.50;         // m

// ---- the cavity (Helmholtz) resonance: "a small peak at 85 Hz, the frequency of the cavity resonance (near F2)" on
// the Integral Hang [WMR08]; "about 85 Hz ... an appropriate positioning on the player's lap can lower the resonance
// to the ding's octave (74 Hz)" [PB]; PANArt tunes it to D2 on the later generation [RS07]. The Gu opening and
// neck are not published: the Helmholtz network solves the effective neck from the frequency (decision of 25/11/2026).
inline constexpr Measured CAVITY_RESONANCE_INTEGRAL_HANG{85.0, 0.02}; // Hz, read on a spectrum
inline constexpr Measured CAVITY_RESONANCE_ON_LAP{74.0, 0.02};        // Hz [PB]
inline constexpr double CAVITY_RESONANCE_TARGET_NOTE_MIDI = 38.0;     // D2 [RS07]

// ---- the vessel [PU]: overall height and diameter; the cavity inside is the ding shell's diameter [RS07]
inline constexpr double HANG_HEIGHT = 0.24;               // m
inline constexpr double HANG_DIAMETER = 0.52;             // m, with the brass flange ring
inline constexpr double MEASURED_DIMENSION_SPREAD = 0.01; // a dimension published to the centimetre

// the shape of the two shells is not published: the cavity volume V = s D^2 H lies between two cones (s = pi / 12)
// and two half ellipsoids (s = pi / 6)
inline constexpr double CAVITY_SHAPE_CONES = std::numbers::pi / 12.0;
inline constexpr double CAVITY_SHAPE_ELLIPSOIDS = std::numbers::pi / 6.0;

// ---- where the instrument radiates from (instruments/handpan/shell_layout.hpp). No layout of the fields is
// published: the ring of fields sits around the ding [RS07], each field halfway along the shell from the ding's edge
// to the rim (a choice); the shells are drawn as half ellipsoids, the upper bound of their shape above, a few
// centimetres off a cone at most

// ---- the outline of the fields [Dz]: elliptic, the ding nearly round, the ring's fields about 7 wide for 10 long.
// Each field shows as large as the plate of its resolved model, scaled as these outlines are to the plates at their
// notes (instruments/handpan/outline_scale.hpp), its axes in their ratio. One hand pan, measured to 5 mm: the ratios
// are not tightened into a law.
inline constexpr std::array<MeasuredFieldAxes, 8> MEASURED_FIELD_AXES{{
    {"F3", 0.185, 0.17}, // the ding
    {"C4", 0.17, 0.125},
    {"C#4", 0.16, 0.12},
    {"D#4", 0.16, 0.115},
    {"F4", 0.145, 0.11},
    {"G4", 0.145, 0.10},
    {"G#4", 0.14, 0.095},
    {"C5", 0.12, 0.085},
}};

// minor over major: the ding's, and the mean of the ring's fields
inline constexpr double DING_AXIS_RATIO = MEASURED_FIELD_AXES[0].minor / MEASURED_FIELD_AXES[0].major;
inline constexpr double RING_FIELD_AXIS_RATIO = []
{
    double sum = 0.0;
    for (std::size_t f = 1; f < MEASURED_FIELD_AXES.size(); ++f)
        sum += MEASURED_FIELD_AXES[f].minor / MEASURED_FIELD_AXES[f].major;
    return sum / static_cast<double>(MEASURED_FIELD_AXES.size() - 1);
}();

// which way the long axes lie is not published (nor read on Anthony's photographs, 16/12/2026): a choice, each ring
// field's long axis toward the ding, the ding's across the player (their left to their right)

// ---- the dimples [US19]: 1 to 2 inches across; each drawn as this share of its field's axes (a choice, that sets the
// D Kurd's from its ding to its highest field inside the patent's range, their mean diameter checked by
// test_field_outlines)
inline constexpr double DIMPLE_DIAMETER_MIN = 0.0254; // m
inline constexpr double DIMPLE_DIAMETER_MAX = 0.0508; // m
inline constexpr double DIMPLE_SHARE = 0.23;
} // namespace grms::handpan
