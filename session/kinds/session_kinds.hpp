// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What any instrument brings to the session, asked of its kind (session/kinds/session_kind.hpp) through its body:
// its voice, its points, its parts compiled, where its player aims on it; and a player of the graph for everything a
// stand holds (session/players/stand_performer.hpp), one part of them for each kind it holds, in the order of the
// kinds (models/instrument_body.hpp).
#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/compiled_part.hpp"
#include "models/instrument_body.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/touch_target.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/kinds/didgeridoo_session.hpp"
#include "session/kinds/hand_pan_session.hpp"
#include "session/kinds/session_kind.hpp"
#include "session/players/stand_performer.hpp"

namespace grms
{
class SessionKinds
{
public:
    static std::size_t points(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) { return kind_of(b).points(b); }, body);
    }

    static std::unique_ptr<InstrumentVoice> voice(const InstrumentBody& body, const AirConditions& air,
                                                  double sample_rate)
    {
        return std::visit([&](const auto& b) { return kind_of(b).voice(b, air, sample_rate); }, body);
    }

    static std::vector<CompiledPart> compile(const InstrumentBody& body, std::size_t instrument)
    {
        return std::visit([instrument](const auto& b) { return kind_of(b).compile(b, instrument); }, body);
    }

    // `voice`, made by voice() for `body`, standing at `pose`
    static std::vector<TouchTarget> targets(const InstrumentBody& body, const InstrumentVoice& voice, const Pose& pose)
    {
        return std::visit([&](const auto& b) { return kind_of(b).targets(voice, pose); }, body);
    }

    // `hands` playing a stand's instruments `instruments` (in the stand's order), each of `bodies` through `voices`
    static std::unique_ptr<StandPerformer> performer(const std::vector<std::size_t>& instruments,
                                                     const std::vector<const InstrumentBody*>& bodies,
                                                     const std::vector<InstrumentVoice*>& voices,
                                                     const PlayerHands& hands)
    {
        Stand stand{instruments, bodies, voices, hands, {}, std::vector<StandPerformer::Route>(instruments.size())};
        add_parts(stand, std::make_index_sequence<std::variant_size_v<InstrumentBody>>{});
        return std::make_unique<StandPerformer>(std::move(stand.parts), instruments, std::move(stand.routes));
    }

private:
    // what a stand's player is made of, part after part
    struct Stand
    {
        const std::vector<std::size_t>& instruments;
        const std::vector<const InstrumentBody*>& bodies;
        const std::vector<InstrumentVoice*>& voices;
        const PlayerHands& hands;
        std::vector<std::unique_ptr<InstrumentPlayer>> parts;
        std::vector<StandPerformer::Route> routes;
    };

    template <class Body>
    static SessionKind<Body> kind_of(const Body&)
    {
        return {};
    }

    template <std::size_t... Kinds>
    static void add_parts(Stand& stand, std::index_sequence<Kinds...>)
    {
        (add_part<Kinds>(stand), ...);
    }

    // the part playing the stand's instruments of kind `Kind`, when it holds some
    template <std::size_t Kind>
    static void add_part(Stand& stand)
    {
        std::vector<std::size_t> instruments;
        std::vector<InstrumentVoice*> voices;
        for (std::size_t i = 0; i < stand.bodies.size(); ++i)
            if (stand.bodies[i]->index() == Kind)
            {
                stand.routes[i] = {stand.parts.size(), instruments.size()};
                instruments.push_back(stand.instruments[i]);
                voices.push_back(stand.voices[i]);
            }
        using Body = std::variant_alternative_t<Kind, InstrumentBody>;
        if (!instruments.empty())
            stand.parts.push_back(SessionKind<Body>::performer(instruments, voices, stand.hands));
    }
};
} // namespace grms
