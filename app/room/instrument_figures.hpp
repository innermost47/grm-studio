// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The figure of an instrument of any kind (app/room/instrument_figure.hpp): as it stands in the room, or alone, for a
// picture (app/widgets/instrument_picture.hpp). One function per kind, found by its body as the session's are
// (session/kinds/session_kind.hpp).
#pragma once

#include <cstddef>
#include <memory>

#include "app/room/instrument_figure.hpp"
#include "models/placed_instrument.hpp"
#include "session/studio_session.hpp"

namespace grms::ui
{
class InstrumentFigures
{
public:
    // instrument `instrument` of `session` where it stands, if the machine plays it (and a hand pan once it is solved)
    static std::unique_ptr<InstrumentFigure> in_room(const StudioSession& session, std::size_t instrument);

    // instrument `instrument` drawn alone, turned as a picture shows it: a hand pan seen from its player's side, a
    // didgeridoo across (its lips to the left); a hand pan solved here when the machine does not play it
    static std::unique_ptr<InstrumentFigure> alone(const StudioSession& session, std::size_t instrument);
};
} // namespace grms::ui
