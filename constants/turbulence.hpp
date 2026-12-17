// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The noise of air forced through a narrow opening (the lips, the glottis, the nostrils), as articulatory speech
// synthesis makes it: a source proportional to how far the opening's squared Reynolds number exceeds a critical
// one. Source:
//   [SS87]  M. M. Sondhi, J. Schroeter, "A hybrid time-frequency domain articulatory speech synthesizer", IEEE Trans.
//           Acoust. Speech Signal Process. 35(7), 955-967 (1987), doi:10.1109/TASSP.1987.1165240: Eqs. (19), (22)-(24)
//           p. 961, the constriction source p. 962, Table I. Its units are CGS: 1 dyn/cm2 = 0.1 Pa.
// The gains and critical numbers were found "by informal listening tests" [SS87], for speech: taken here for the
// lips of a didgeridoo player, a choice no measurement of the instrument confirms.
#pragma once

namespace grms::turbulence
{
// the viscosity of the air the synthesizer breathes, 1.86e-4 dyn s/cm2 [SS87] Table I
inline constexpr double VISCOSITY = 1.86e-5; // Pa s

// a constriction downstream of the glottis: Re_crit^2 = 3500^2, gain "about 0.0001" dyn/cm2 [SS87] p. 962, its
// noise flow p_n / R_n set in parallel just after the opening
inline constexpr double CONSTRICTION_CRITICAL_REYNOLDS = 3500.0;
inline constexpr double CONSTRICTION_GAIN = 1.0e-5; // Pa
// aspiration at the glottis: Re_crit^2 = 2700^2, gain "about 2 x 10^-6" dyn/cm2 [SS87] Eq. (19)
inline constexpr double ASPIRATION_CRITICAL_REYNOLDS = 2700.0;
inline constexpr double ASPIRATION_GAIN = 2.0e-7; // Pa

// the flow smoothed before its Reynolds number is taken, cut at 2000 Hz [SS87] Eq. (23) ("not critical")
inline constexpr double SMOOTHING_CUTOFF = 2000.0; // Hz
// the rate the gains were heard at: one uniform number per sample at 20 kHz [SS87] p. 962; at another rate the
// numbers are scaled so that the noise's spectral density stays the one heard, and kept below the half of it that
// was heard (two second-order Butterworth low-passes there, a fourth-order Linkwitz-Riley: steep enough that what
// little passes above it no longer depends on the rate)
inline constexpr double REFERENCE_RATE = 20000.0; // Hz
inline constexpr double HEARD_BAND = REFERENCE_RATE / 2.0; // Hz
} // namespace grms::turbulence
