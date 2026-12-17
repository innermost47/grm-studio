// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What every kind of instrument of the project says of itself (models/instrument_body.hpp), for what does not care
// which kind it is: its sort in the catalogue (constants/catalogue.hpp), whether it rests on its player's body rather
// than on a stand (a didgeridoo always does: at the lips), whether it leans on its support, the same instrument built
// the same (its parts and where it stands aside).
#pragma once

#include <cstdint>
#include <tuple>
#include <type_traits>
#include <variant>

#include "constants/catalogue.hpp"
#include "models/instrument_body.hpp"
#include "models/instrument_kind.hpp"

namespace grms
{
class InstrumentBodies
{
public:
    static const InstrumentKind& kind(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) -> const InstrumentKind& { return kind_of(b); }, body);
    }

    // on the player's body (a hand pan on the lap): it follows the body, no stand raises it
    static bool on_body(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) { return on_body_of(b); }, body);
    }

    static void set_on_body(InstrumentBody& body, bool on)
    {
        std::visit([on](auto& b) { set_on_body_of(b, on); }, body);
    }

    // leaning on its support (models/installed.hpp): no hand holds it
    static bool supported(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) { return supported_of(b); }, body);
    }

    static void set_supported(InstrumentBody& body, bool on)
    {
        std::visit([on](auto& b) { set_supported_of(b, on); }, body);
    }

    // `a` and `b` the same instrument, built the same, whatever is composed for them
    static bool same_build(const InstrumentBody& a, const InstrumentBody& b)
    {
        return a.index() == b.index() && std::visit(
                                             [&b](const auto& one) {
                                                 using Body = std::decay_t<decltype(one)>;
                                                 return built(one) == built(std::get<Body>(b));
                                             },
                                             a);
    }

private:
    static const InstrumentKind& kind_of(const handpan::HandPanBody&) { return catalogue::HAND_PAN; }
    static bool on_body_of(const handpan::HandPanBody& b) { return b.settings.on_lap; }
    static void set_on_body_of(handpan::HandPanBody& b, bool on) { b.settings.on_lap = on; }
    static const handpan::Settings& built(const handpan::HandPanBody& b) { return b.settings; }
    static bool supported_of(const handpan::HandPanBody&) { return false; }
    static void set_supported_of(handpan::HandPanBody&, bool) {}

    static const InstrumentKind& kind_of(const didgeridoo::DidgeridooBody&) { return catalogue::DIDGERIDOO; }
    static bool on_body_of(const didgeridoo::DidgeridooBody&) { return true; }
    static void set_on_body_of(didgeridoo::DidgeridooBody&, bool) {}
    static std::tuple<const didgeridoo::BoreDesign&, const didgeridoo::BoreWall&, const std::uint64_t&>
    built(const didgeridoo::DidgeridooBody& b)
    {
        return std::tie(b.design, b.wall, b.tree);
    }
    static bool supported_of(const didgeridoo::DidgeridooBody& b) { return b.supported; }
    static void set_supported_of(didgeridoo::DidgeridooBody& b, bool on) { b.supported = on; }
};
} // namespace grms
