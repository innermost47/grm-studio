// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <variant>

#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/handpan/hand_pan_body.hpp"

namespace grms
{
// what an instrument of the project is, by its kind, and the parts composed for it: a closed set of values (Anthony,
// 17/12/2026), compared, copied for the undo and written to the project's file as they are; what each kind does
// lives in its own classes (modules/instruments/instrument_bodies.hpp). An external plug-in will be one more
// alternative, its identity and its state.
using InstrumentBody = std::variant<handpan::HandPanBody, didgeridoo::DidgeridooBody>;
} // namespace grms
