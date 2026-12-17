// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Hand pans as the tests write and read them in a project (models/instrument_body.hpp): a body of `notes`, the hand
// pan an instrument is, one playing parts.
#pragma once

#include <variant>
#include <vector>

#include "models/handpan/hand_pan_body.hpp"
#include "models/placed_instrument.hpp"

namespace grms::test
{
inline handpan::HandPanBody hand_pan(std::vector<int> notes)
{
    handpan::HandPanBody body;
    body.settings.notes = std::move(notes);
    return body;
}

// a hand pan of the project with these parts composed for it
inline PlacedInstrument playing(std::vector<handpan::HandPanPart> parts)
{
    PlacedInstrument instrument;
    std::get<handpan::HandPanBody>(instrument.body).parts = std::move(parts);
    return instrument;
}

inline handpan::HandPanBody& pan(PlacedInstrument& instrument)
{
    return std::get<handpan::HandPanBody>(instrument.body);
}

inline const handpan::HandPanBody& pan(const PlacedInstrument& instrument)
{
    return std::get<handpan::HandPanBody>(instrument.body);
}
} // namespace grms::test
