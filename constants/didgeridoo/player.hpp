// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's player: how hard and how long they blow, circular breathing, toots, singing while playing
// (docs/didgeridoo.md). Sources:
//   [T06]  A. Z. Tarnopolsky et al., "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) I.
//          Experiment", J. Acoust. Soc. Am. 119, 1194-1204 (2006).
//   [F06]  N. H. Fletcher et al., "... II. Theory", J. Acoust. Soc. Am. 119, 1205-1213 (2006).
//   [F01]  N. H. Fletcher, L. C. L. Hollenberg, J. Smith, J. Wolfe, "The didjeridu and the vocal tract", Proc. ISMA
//          2001, Perugia, 87-90.
//   [W24]  J. Wolfe, J. Smith, "A review of didjeridu (didgeridoo) acoustics", Proc. Mtgs. Acoust. 52, 035004
//          (2024), doi:10.1121/2.0001868.
//   [HDP71] H. Hollien, D. Dew, P. Philips, "Phonational frequency ranges of adults", J. Speech Hear. Res. 14(4),
//          755-760 (1971), doi:10.1044/jshr.1404.755 (332 men and 202 women, 18 to 36 years old).
//   [KF22] E. Krzych-Falta, P. Szczesnowicz-Dabrowska, B. Samolinski, A. Grzanka, O. Wojas, "The normal ranges of
//          selected acoustic rhinometry parameters depending on age and sex", Adv. Dermatol. Allergol. 39(1), 171-181
//          (2022), doi:10.5114/ada.2021.105360 (acoustic rhinometry of 444 people, 6 to 76 years old).
#pragma once

#include "models/measured_range.hpp"

namespace grms::didgeridoo
{
// the drone: 55 to 80 Hz, "usually about 70 Hz" [F06] [F01]
inline constexpr MeasuredRange DRONES{55.0, 80.0}; // Hz
inline constexpr double USUAL_DRONE = 70.0;        // Hz

// circular breathing [T06] Fig. 10: mouth pressure and flow while playing, the length of an inhalation
inline constexpr MeasuredRange MOUTH_PRESSURES{800.0, 2000.0}; // Pa
inline constexpr MeasuredRange FLOWS{0.1e-3, 0.3e-3};          // m3/s
inline constexpr double INHALATION = 0.2;                      // s, "typically"
// breathing in through the nose [W24]: the narrowest opening of each nasal cavity (the nasal valve), men, right and
// left sides, every age group [KF22]
inline constexpr MeasuredRange NASAL_VALVE_AREAS{0.37e-4, 0.61e-4}; // m2, each side
// the blowing pressure of [F06] Table I (a model value)
inline constexpr double MODEL_MOUTH_PRESSURE = 1000.0; // Pa

// toots, the second resonance sounded briefly: 2.5 to 3 times the drone [F06]
inline constexpr MeasuredRange TOOTS{2.5, 3.0};

// singing while playing: f = 71 Hz, sung g = 106 Hz (a fifth above), components on multiples of g - f = f / 2
// [W24] Fig. 4
inline constexpr double SUNG_EXAMPLE_DRONE = 71.0;  // Hz
inline constexpr double SUNG_EXAMPLE_VOICE = 106.0; // Hz

// singing glides "give a large range of timbres that are often used to imitate the cries of animals": the
// heterodynes of the voice and the lips glide with it, some in either direction, and the lips lip down easily [W24]
// the voice a man can phonate: the means of the lowest and the highest frequencies of 332 men, falsetto included,
// 38 semitones [HDP71] (traditionally, initiated men play the instrument [W24])
inline constexpr MeasuredRange MALE_PHONATION{78.0, 698.0}; // Hz

// the sound pressure in the mouth, comfortable playing [W24]
inline constexpr MeasuredRange MOUTH_LEVELS{130.0, 145.0}; // dB re 20 uPa

// how the player holds it (Anthony, 17/12/2026): the mouth end at the lips, the bore straight before them down to the
// open end resting on the floor, never steeper than MOST_SLOPE (the head bent over it otherwise); a bore too short
// for it leans its open end on its support. The nose 4 cm above the lips, square to the bore (choices)
inline constexpr double MOST_SLOPE = 60.0;      // degrees below level
inline constexpr double NOSE_ABOVE_LIPS = 0.04; // m

// how often the player looks at their part: what they do changes every CONTROL_SAMPLES samples (a third of a
// millisecond at 48 kHz, finer than any change of the lanes, a knot a 48th of a quarter note: a choice)
inline constexpr int CONTROL_SAMPLES = 16;
} // namespace grms::didgeridoo
