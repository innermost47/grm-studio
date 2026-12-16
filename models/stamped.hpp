// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Something sent to the audio thread for the instruments of a roster (models/graph_roster.hpp): the roster's revision
// the sender knew of when it made it. The audio graph takes it only for places that have held the same instrument
// since then, so that nothing made for an instrument gone reaches the one that took its place.
#pragma once

#include <cstdint>

namespace grms
{
template <class T>
struct Stamped
{
    std::uint64_t roster = 0;
    T value{};
};
} // namespace grms
