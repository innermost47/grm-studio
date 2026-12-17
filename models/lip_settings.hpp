// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's lips as the valve of [F06] Eq. (9), m z'' + gamma z' + m w0^2 (z - z0) = A (p_M - p_D), written for the
// open area S they leave: S'' + (w0 / Q) S' + w0^2 (S - S0) = K (p_M - p_D). No source gives m, gamma or A for a
// didgeridoo player: these four are solved from what was measured of their motion (instruments/didgeridoo).
#pragma once

namespace grms
{
struct LipSettings
{
    double natural_frequency; // Hz, w0 / 2 pi: set by the lips' mass and tension
    double quality;           // w0 m / gamma
    double rest_area;         // m2, S0: the opening with no pressure across (negative: pressed together)
    double gain;              // m2/(Pa s2), K: the opening a pressure difference drives
};
} // namespace grms
