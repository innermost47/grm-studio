// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a didgeridoo player is doing at a moment: how hard they blow, how tight their lips are, where their tongue
// is, whether they sing and at what pitch, whether the air comes from the lungs or from the cheeks (circular
// breathing). Changed while the instrument sounds, from one block to the next.
#pragma once

namespace grms::didgeridoo
{
struct Playing
{
    double pressure = 0.0;     // Pa, behind the tract: the lungs', or the cheeks' while breathing in
    double tension = 1.0;      // the lips' natural frequency over its calibrated value (toots: near the second mode)
    double tongue = 0.0;       // 0 low, 1 high near the palate (the vowel)
    double voice = 0.0;        // Hz, the sung pitch; 0 when not singing
    double voice_depth = 1.0;  // how far the folds close each cycle: 1 shut [F06] Eq. (28), 0 left apart (breathy)
    bool cheeks = false;       // breathing in through the nose: the mouth sealed from the lungs
};
} // namespace grms::didgeridoo
