// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the player articulates what a didgeridoo part asks (instruments/didgeridoo/part_performance.hpp): the breath
// let through by the tongue at an attack, the air stopped around a toot, the tongue gliding to seal the mouth before
// a breath through the nose, the vocal folds coming together. "Every note is attacked as players attack it": a loop
// blown up slowly with the tongue high settles on the second resonance with the lips barely moving, a regime no
// player keeps. Choices, heard on the listening renders of 16b' (tools/render_didgeridoo.cpp), not measurements; only
// the toot's aim was swept.
#pragma once

namespace grms::didgeridoo
{
inline constexpr double TONGUED = 0.003;     // s, the breath let through by the tongue
inline constexpr double STOP = 0.015;        // s, the air stopped by the tongue before a toot starts or ends
inline constexpr double CLOSING = 0.005;     // s, the tongue closing on the air
inline constexpr double GLIDE = 0.025;       // s, the tongue from one place to the next
inline constexpr double VOICE_ONSET = 0.03;  // s, the folds coming together or apart
inline constexpr double CHEEK_PUSH = 0.3;    // the cheeks squeezing harder than the lungs blow
inline constexpr double TOOT_PUSH = 0.1;     // the breath pushed into a toot
// a toot's tension over the second resonance's ratio: on the calibration bore (f2 = 2.78 f1) a sweep found 1.5 to 2
// lands on it, 1.6 taken; the player aims at the second resonance of every bore the same way
inline constexpr double TOOT_AIM = 1.6 / 2.78;
} // namespace grms::didgeridoo
