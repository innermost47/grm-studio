// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a kind of instrument brings to the session, found from its body (models/instrument_body.hpp): each body's
// specialisation (session/kinds/hand_pan_session.hpp) says how it is solved into a voice, how many points it radiates
// from, how its parts are played, where its player aims on it and who plays it in the audio graph. A body without one
// does not compile: every kind of the closed set is played (Anthony, 17/12/2026).
#pragma once

namespace grms
{
template <class Body>
struct SessionKind;
} // namespace grms
