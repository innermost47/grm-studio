// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the didgeridoo brings to the session (session/kinds/session_kind.hpp): its voice, its bore solved on its own
// worker (session/voices/didgeridoo_voice.hpp) in the room's air, two points (its open end, its player's nose), its
// parts read along the clock rather than sent as gestures (none compiled, their lengths kept for the song), nothing a
// hand aims at, and its player's mouth (session/players/didgeridoo_performer.hpp): one didgeridoo at their lips at
// most.
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "models/air_conditions.hpp"
#include "models/compiled_part.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/touch_target.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/kinds/session_kind.hpp"
#include "session/players/didgeridoo_performer.hpp"
#include "session/voices/didgeridoo_voice.hpp"

namespace grms
{
class DidgeridooSession
{
public:
    static std::size_t points(const didgeridoo::DidgeridooBody&) { return didgeridoo::DidgeridooLayout::POINTS; }

    // its voice, asked to solve `body`'s bore in `air` at `sample_rate`
    static std::unique_ptr<InstrumentVoice> voice(const didgeridoo::DidgeridooBody& body, const AirConditions& air,
                                                  double sample_rate)
    {
        auto voice = std::make_unique<DidgeridooVoice>(sample_rate, air);
        voice->request({body.design, body.wall, body.tree, air});
        return voice;
    }

    // its parts, no gesture in them: each as long as its bars
    static std::vector<CompiledPart> compile(const didgeridoo::DidgeridooBody& body, std::size_t)
    {
        std::vector<CompiledPart> parts;
        for (const didgeridoo::DidgeridooPart& part : body.parts)
            parts.push_back({{}, didgeridoo::DidgeridooLanes::beats(part.signature, part.bars)});
        return parts;
    }

    // what a hand aims at on it: nothing (the lips play it)
    static std::vector<TouchTarget> targets(const InstrumentVoice&, const Pose&) { return {}; }

    // the mouth of a player blowing into `voices`, the stand's instruments `instruments`: one at most
    static std::unique_ptr<InstrumentPlayer> performer(const std::vector<std::size_t>& instruments,
                                                       const std::vector<InstrumentVoice*>& voices, const PlayerHands&)
    {
        if (voices.size() != 1 || instruments.size() != 1)
            throw std::invalid_argument("a player blows into more didgeridoos than one pair of lips can");
        return std::make_unique<DidgeridooPerformer>(instruments.front(), &of(*voices.front()));
    }

    // a voice made by voice() as the didgeridoo's voice it is
    static DidgeridooVoice& of(InstrumentVoice& voice)
    {
        auto* didgeridoo = dynamic_cast<DidgeridooVoice*>(&voice);
        if (didgeridoo == nullptr)
            throw std::logic_error("a didgeridoo played by another kind's voice");
        return *didgeridoo;
    }
};

template <>
struct SessionKind<didgeridoo::DidgeridooBody> : DidgeridooSession
{
};
} // namespace grms
