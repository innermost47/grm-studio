// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the hand pan brings to the session (session/kinds/session_kind.hpp): its voice solved on its own worker
// (session/voices/handpan_voice.hpp), a point for each field and its Gu, its parts compiled into gestures
// (instruments/handpan/pattern_compiler.hpp), its fields as its player's hands aim at them
// (session/players/handpan_targets.hpp), and the hands of a player of hand pans
// (session/players/handpan_performer.hpp), as many hand pans as two hands can play at most.
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "constants/handpan/sound.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "models/air_conditions.hpp"
#include "models/compiled_part.hpp"
#include "models/handpan/hand_pan_body.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/touch_target.hpp"
#include "session/instrument_player.hpp"
#include "session/instrument_voice.hpp"
#include "session/kinds/session_kind.hpp"
#include "session/players/handpan_performer.hpp"
#include "session/players/handpan_targets.hpp"
#include "session/voices/handpan_voice.hpp"

namespace grms
{
class HandPanSession
{
public:
    // the points a hand pan of `fields` fields radiates from: each field, then the Gu
    static std::size_t points(std::size_t fields) { return static_cast<std::size_t>(HandpanVoice::points_of(fields)); }
    static std::size_t points(const handpan::HandPanBody& body) { return points(body.settings.notes.size()); }

    // its voice, asked to solve `body` at `sample_rate` (its settings say its air's temperature)
    static std::unique_ptr<InstrumentVoice> voice(const handpan::HandPanBody& body, const AirConditions&,
                                                  double sample_rate)
    {
        auto voice = std::make_unique<HandpanVoice>(body.settings.notes.size());
        voice->request({body.settings, sample_rate});
        return voice;
    }

    // each of its parts compiled once for instrument `instrument`, as the song compiler lays them (their lifts not
    // looped)
    static std::vector<CompiledPart> compile(const handpan::HandPanBody& body, std::size_t instrument)
    {
        std::vector<CompiledPart> parts;
        for (const handpan::HandPanPart& part : body.parts)
            parts.push_back({handpan::PatternCompiler::compile(part.pattern, body.settings.notes, instrument, false),
                             part.pattern.length_beats()});
        return parts;
    }

    // where its player aims on it, standing at `pose`: each field (none before its model)
    static std::vector<TouchTarget> targets(const InstrumentVoice& voice, const Pose& pose)
    {
        const std::shared_ptr<const handpan::HandpanModel> model = of(voice).model();
        return model != nullptr ? HandpanTargets::of(model->sound(), pose) : std::vector<TouchTarget>{};
    }

    // the hands of `hands` playing `voices`, the stand's instruments `instruments`
    static std::unique_ptr<InstrumentPlayer> performer(const std::vector<std::size_t>& instruments,
                                                       const std::vector<InstrumentVoice*>& voices,
                                                       const PlayerHands& hands)
    {
        if (voices.size() > static_cast<std::size_t>(handpan::MAX_PANS_PER_PLAYER))
            throw std::invalid_argument("a player of the session plays more hand pans than two hands can");
        std::vector<HandpanVoice*> pans;
        for (InstrumentVoice* voice : voices)
            pans.push_back(&of(*voice));
        return std::make_unique<HandpanPerformer>(instruments, pans, hands);
    }

    // a voice made by voice() as the hand pan's voice it is
    static HandpanVoice& of(InstrumentVoice& voice) { return const_cast<HandpanVoice&>(of(std::as_const(voice))); }
    static const HandpanVoice& of(const InstrumentVoice& voice)
    {
        const auto* pan = dynamic_cast<const HandpanVoice*>(&voice);
        if (pan == nullptr)
            throw std::logic_error("a hand pan played by another kind's voice");
        return *pan;
    }
};

template <>
struct SessionKind<handpan::HandPanBody> : HandPanSession
{
};
} // namespace grms
