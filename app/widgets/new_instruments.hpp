// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instruments a player's card offers to add, one of each kind of the catalogue (constants/catalogue.hpp), as each
// is first made: a hand pan in D Kurd, the calibration didgeridoo (smooth, 1.5 m), until changed in the panel.
#pragma once

#include <vector>

#include "constants/handpan/scales.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/handpan/hand_pan_body.hpp"
#include "models/instrument_body.hpp"

namespace grms::ui
{
class NewInstruments
{
public:
    // in the catalogue's order
    static const std::vector<InstrumentBody>& offered()
    {
        static const std::vector<InstrumentBody> made = [] {
            handpan::HandPanBody pan;
            pan.settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
            return std::vector<InstrumentBody>{pan, didgeridoo::DidgeridooBody{}};
        }();
        return made;
    }
};
} // namespace grms::ui
