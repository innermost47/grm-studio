// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the session plays (session/studio_session.hpp): the piece as the conductor says, or one of its sections looped
// while a part of it is composed (Anthony, 16/12/2026: a card is heard with all its instruments); one instrument alone
// or all of them. The conductor itself is never changed by it.
#pragma once

namespace grms
{
struct Listening
{
    static constexpr int PIECE = -1;  // no section looped: the piece
    static constexpr int TUTTI = -1;  // no instrument alone: all of them

    int section = PIECE; // the section looped, an index in the conductor's
    int solo = TUTTI;    // the instrument heard alone, an index in the session's

    bool operator==(const Listening&) const = default;
};
} // namespace grms
