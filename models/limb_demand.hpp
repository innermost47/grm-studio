// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/limb_set.hpp"
#include "models/limb_use.hpp"

namespace grms
{
// what an instrument asks of a player's body (models/instrument_kind.hpp): between `least` and `most` of the limbs it
// can be played with, struck with or held; a support can take the place of the limbs a supportable demand holds (a
// didjeridoo on its stand frees the hand that held it)
struct LimbDemand
{
    const char* what = "";  // "strikes the fields", "holds the instrument": said when a stand refuses it
    LimbSet limbs;          // the limbs that can meet it
    LimbUse use = LimbUse::strikes;
    int least = 1;          // 0: the instrument plays without it (a voice sung into a didjeridoo)
    int most = 1;
    Side prefers = Side::strong;
    bool supportable = false;
};
} // namespace grms
