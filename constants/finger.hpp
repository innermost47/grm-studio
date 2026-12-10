// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The measured data of a player's finger, each value with its source and its spread, then the choices and the
// numerics of the finger exciter (modules/exciters/finger/). Sources:
//   [HH97]   A. Z. Hajian, R. D. Howe, "Identification of the mechanical impedance at the human finger tip",
//            J. Biomech. Eng. 119(1), 109-114 (1997), as quoted by M. K. O'Malley, A. Gupta, "Haptic interfaces"
//            (2008): "equivalent mass ... 3.5 to 8.7 g ... damping and stiffness increased linearly with force",
//            fingertip forces 2-20 N.
//   [J03]    D. L. Jindrich, Y. Zhou, T. Becker, J. T. Dennerlein, "Non-linear viscoelastic models predict fingertip
//            pulp force-displacement characteristics during voluntary tapping", J. Biomech. 36(4), 497-503 (2003),
//            abstract: "very rapid (less than 5 ms) force transients ... Energy dissipation by the fingertip averaged
//            81%, and varied little (<3%) across conditions".
//   [JBD04]  D. L. Jindrich, A. D. Balakrishnan, J. T. Dennerlein, "Finger joint impedance during tapping on a
//            computer keyswitch", J. Biomech. (2004): the force transducer of these measurements "had ... a resonant
//            frequency of 1000 Hz".
//   [K06]    P. L. Kuo, D. L. Lee, D. L. Jindrich, J. T. Dennerlein, "Finger joint coordination during tapping",
//            J. Biomech. 39 (2006): fingertip velocity at the start of contact 0.45 (SD 0.04) m/s.
//   [D16]    J. Dallard, "Modelisation du doigt dans un contexte de manipulation fine : une approche elements finis
//            et experimentale", PhD thesis, Universite Claude Bernard Lyon 1 (2016), HAL tel-01356196: index pulp
//            deflection under a plane, by MRI, 7 subjects (Table 4.6): from 2 N to 4 N the pulp goes 0.17 mm (all
//            subjects, 15 degrees) to 0.28-0.29 mm (45 degrees; 15 degrees without two subjects) deeper, "strain
//            hardening"; "une reponse fortement non-lineaire avec une raideur variable qui evolue avec le chargement".
//   [H24]    C. Heimhofer, A. Neumann, I. Odermatt, M. Bachinger, N. Wenderoth, "Finger-specific effects of age on
//            tapping speed and motor fatigability", Front. Hum. Neurosci. 18, 1427336 (2024), open access: maximal
//            single-finger tapping on a touch screen, 30 s trials, young (18-30 years, 194 subjects) and aged (50-70
//            years, 176); "Tapping with the index finger was fastest"; the aged averaged 5.2 Hz (text). The young's
//            means are printed in no sentence: read from Figure 3A (10/12/2026), index about 6.3 Hz, middle about
//            6.0 Hz, the young's index from about 4.7 to 8.8 Hz (one subject at 13 Hz left aside).
#pragma once

#include "models/measured.hpp"

namespace grms::finger
{
// ---- the finger, as a mass on the pulp [HH97]
inline constexpr double MASS_MIN = 3.5e-3; // kg
inline constexpr double MASS_MAX = 8.7e-3; // kg

// ---- the pulp's force transient: shorter than 5 ms [J03], and no shorter than the 1 ms period of the force
// transducer that measured it [JBD04]: its duration lies between the two
inline constexpr double PULP_CONTACT_MIN = 1.0e-3; // s
inline constexpr double PULP_CONTACT_MAX = 5.0e-3; // s

// ---- the pulp hardens [D16]: doubling the force (2 N to 4 N) presses it this much deeper. An exponential pulp,
// F = a exp(b d), is then as stiff as it is loaded, k = b F, b = ln(2) / step: the stiffness [HH97] saw grow
// linearly with the force
inline constexpr double PULP_FORCE_RATIO = 2.0;
inline constexpr double PULP_DEFLECTION_STEP_MIN = 0.17e-3; // m
inline constexpr double PULP_DEFLECTION_STEP_MAX = 0.29e-3; // m
// and how deep a pulp pressed at 2 N goes, from where it first touches [D16] (Table 4.6 and p. 73: 2.81 mm at 15
// degrees, the five subjects whose deflection grows from 2 N to 4 N; 2.79 mm (SD 0.26) all seven): the scale a of
// its exponential law, a = F / (exp(b d) - 1)
inline constexpr double PULP_REFERENCE_FORCE = 2.0;                   // N
inline constexpr double PULP_DEFLECTION_AT_REFERENCE_FORCE = 2.81e-3; // m

// ---- the energy the pulp dissipates in a tap [J03], 81 % varying by less than 3 %: the rest bounces back,
// e^2 = 1 - dissipated
inline constexpr Measured PULP_ENERGY_DISSIPATED{0.81, 0.03};

// ---- the fingertip velocity at contact of a tap on a keyswitch [K06]: 0.45 m/s, SD 0.04 m/s
inline constexpr Measured TAP_VELOCITY{0.45, 0.09}; // m/s

// ---- the fastest one finger strikes again and again [H24]: the young's index, read from Figure 3A (spread: half the
// young's range of index rates, of the mean). A hand that just struck needs 1 / rate before it strikes again
inline constexpr Measured TAP_RATE{6.3, 0.33}; // Hz

// ---- the fingertip forces over which [HH97] measured the finger
inline constexpr double FORCE_MIN = 2.0;  // N
inline constexpr double FORCE_MAX = 20.0; // N

// ---- a finger laid on a body to damp it (a muted note, a harmonic) presses lightly: the lightest force [HH97]
// measured. Its pulp is then as stiff as b F [D16], and dissipates PULP_ENERGY_DISSIPATED of the energy it stores in
// each cycle [J03] (a tap's figure, taken for the body's cycles)
inline constexpr double REST_FORCE = FORCE_MIN; // N

// ---- a MIDI velocity is a fingertip velocity: the reference tap [K06] at velocity 64, an octave of speed every
// 32 steps (0.11 m/s at 1, 1.8 m/s at 127). A choice, not a measurement: Anthony's to tune by ear
inline constexpr int MIDI_VELOCITY_REFERENCE = 64;
inline constexpr double MIDI_VELOCITY_STEPS_PER_DOUBLING = 32.0;

// ---- the numerics of the exciter, not data
// an impact is kept as the mean force over this many equal stretches of its contact
inline constexpr int IMPACT_POINTS = 256;
// the impact's time step: half a period of the stiffest the pulp gets, cut in this many steps
inline constexpr double IMPACT_STEPS_PER_HALF_PERIOD = 4000.0;
// far beyond any tap's contact: a safeguard
inline constexpr double IMPACT_MAX_SECONDS = 0.1; // s
// the spectrum averaged over the contact's uncertainty: this many samples of the log-normal on each side, over this
// many sigmas
inline constexpr int SPECTRUM_HALF_WIDTH = 24;
inline constexpr double SPECTRUM_EXTENT = 3.0;
// the pulses sounding at once (a roll of the fastest hands overlaps a few)
inline constexpr int MAX_CONTACTS = 32;

// where the strike network starts from: not data, a starting point (a different one moves results by an ulp)
inline constexpr double START_MASS = 6e-3;            // kg
inline constexpr double START_RESTITUTION = 0.4;
inline constexpr double START_BOUNCE = 1.4; // 1 + e, written out: the sum may round elsewhere
inline constexpr double START_PULP_HARDENING = 3000.0; // 1/m
inline constexpr double START_DEFLECTION_STEP = 2e-4;  // m
inline constexpr double START_IMPULSE = 4e-3;          // N s
inline constexpr double START_PEAK_FORCE = 3.0;        // N
inline constexpr double START_PULP_STIFFNESS = 1e4;    // N/m
inline constexpr double START_CONTACT_TIME = 3e-3;     // s
} // namespace grms::finger
