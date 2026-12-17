// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the instruments of a player's stand install (Anthony, 16/12/2026: "an installation credible and coherent"). A
// player's place (models/player.hpp) is the point of the floor at their back (the back of the seat, or their heels),
// turned the way they face; their body is that of no one in particular (constants/body.hpp). Each sort says where it
// rests when they sit and when they stand (models/installation.hpp): its axis level with that place of the body, its
// rim against their belly. The first instrument of a place stands there, right before them (a hand pan on the lap of a
// seated player: on their body); the next ones stand on stands at the same height, turned about the player's back on
// either side so that neighbours stand a gap apart rim to rim, the strong hand's side first, then the weak one's, then
// further round, each facing the player. What is held at the lips (a didgeridoo) follows the body too, facing away from
// the player, its bore descending to the floor (instruments/didgeridoo/didgeridoo_layout.hpp). The stand follows its
// player; an instrument moved by hand stays theirs to play while a shoulder reaches some of it (its rim taken level;
// the shoulders halfway between the back and the belly: a choice), and is raised or lowered only where a human plays:
// where the hands play it, from a heavy task's height under the elbow to a precision task's above it
// (constants/work_height.hpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "constants/angles.hpp"
#include "constants/body.hpp"
#include "constants/work_height.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "models/instrument_body.hpp"
#include "models/height_range.hpp"
#include "models/installed.hpp"
#include "models/instrument_kind.hpp"
#include "models/player.hpp"
#include "modules/instruments/instrument_bodies.hpp"
#include "modules/players/average_body.hpp"
#include "scene/geometry/frame.hpp"

namespace grms
{
class StandInstaller
{
public:
    // instrument `slot` of `kind` among those `player` has at the same place of their body (0 the first)
    static Installed install(const Player& player, const InstrumentKind& kind, std::size_t slot)
    {
        const BodyPlace place = place_of(kind, player.posture);
        const double out = reach_out(kind);
        const double step =
            2.0 * std::asin(std::min(1.0, (kind.installation.radius + 0.5 * body::STAND_GAP) / out));
        const auto round = static_cast<double>((slot + 1) / 2);
        const bool strong_side = slot % 2 == 1;
        const bool right = strong_side == (player.hands.handedness == Handedness::right_handed);
        const double turn = (right ? -1.0 : 1.0) * round * step; // the player's left is positive
        const Pose local{{out * std::cos(turn), out * std::sin(turn), height(place)},
                         turn / angles::RADIANS_PER_DEGREE};
        return {Frame(level(player.place)).to_room(local), (place == BodyPlace::lap && slot == 0) || at_lips(place)};
    }

    // an instrument of `body`, as above, then as its body sits there: a didgeridoo's bore down from the lips
    static Installed install(const Player& player, const InstrumentBody& body, std::size_t slot)
    {
        Installed installed = install(player, InstrumentBodies::kind(body), slot);
        if (const auto* held = std::get_if<didgeridoo::DidgeridooBody>(&body))
        {
            const double length = held->design.length, lips = installed.pose.position.z;
            installed.pose.pitch = -didgeridoo::DidgeridooLayout::slope(length, lips);
            installed.supported = didgeridoo::DidgeridooLayout::supported(length, lips);
        }
        return installed;
    }

    // where a player sits or stands to play `instrument`, a `kind` posed there, as their first one (straight before
    // them, whatever its height)
    static Pose place_for(const InstrumentKind& kind, const Pose& instrument)
    {
        const double yaw = instrument.yaw * angles::RADIANS_PER_DEGREE, out = reach_out(kind);
        return {{instrument.position.x - out * std::cos(yaw), instrument.position.y - out * std::sin(yaw), 0.0},
                instrument.yaw};
    }

    // `instrument` of a player who moves from `from` to `to`, moved and turned with them
    static Pose follow(const Pose& from, const Pose& to, const Pose& instrument)
    {
        const Pose local{Frame(level(from)).to_local(instrument.position), instrument.yaw - from.yaw,
                         instrument.pitch, instrument.roll};
        return Frame(level(to)).to_room(local);
    }

    // whether `player` reaches some of `kind` posed at `instrument` from a shoulder, some of it before the line of their
    // shoulders (a choice: hands strike what lies before the body, not behind it)
    static bool reachable(const Player& player, const InstrumentKind& kind, const Pose& instrument)
    {
        const Vector3 at = Frame(level(player.place)).to_local(instrument.position);
        const double shoulder_z =
            player.posture == Posture::seated
                ? AverageBody::metres(body::POPLITEAL_HEIGHT) + AverageBody::metres(body::SITTING_SHOULDER_HEIGHT)
                : AverageBody::metres(body::SHOULDER_HEIGHT);
        const double half_breadth = 0.5 * AverageBody::metres(body::SHOULDER_BREADTH);
        const double arm = AverageBody::metres(body::UPPER_LIMB_LENGTH);
        const double shoulder_x = 0.5 * AverageBody::metres(body::ABDOMINAL_DEPTH);
        if (at.x + kind.installation.radius < shoulder_x)
            return false;
        for (const double side : {-half_breadth, half_breadth})
        {
            const double level_gap =
                std::max(0.0, std::hypot(at.x - shoulder_x, at.y - side) - kind.installation.radius);
            if (std::hypot(level_gap, at.z - shoulder_z) <= arm)
                return true;
        }
        return false;
    }

    // the height of `place` above the floor, m
    static double height(BodyPlace place)
    {
        switch (place)
        {
        case BodyPlace::lap:
            return AverageBody::metres(body::POPLITEAL_HEIGHT) + AverageBody::metres(body::THIGH_CLEARANCE);
        case BodyPlace::seated_lips:
            return AverageBody::metres(body::POPLITEAL_HEIGHT) + AverageBody::metres(body::SITTING_EYE_HEIGHT) -
                   body::LIPS_BELOW_EYES;
        case BodyPlace::standing_lips:
            return AverageBody::metres(body::EYE_HEIGHT) - body::LIPS_BELOW_EYES;
        case BodyPlace::before_hips:
            break;
        }
        return AverageBody::metres(body::HIP_HEIGHT);
    }

    // how high the elbow of a player of `posture` is above the floor: arm hanging, or resting when seated (the seat
    // as high as the back of the knee)
    static double elbow_height(Posture posture)
    {
        return posture == Posture::seated
                   ? AverageBody::metres(body::POPLITEAL_HEIGHT) + AverageBody::metres(body::SITTING_ELBOW_HEIGHT)
                   : AverageBody::metres(body::ELBOW_HEIGHT);
    }

    // the heights (of its pose) `kind` stands at for a player of `posture` to play it: where the hands play it from
    // LOWEST_BELOW_ELBOW under the elbow to HIGHEST_ABOVE_ELBOW above it, never into the floor
    static HeightRange comfortable(const InstrumentKind& kind, Posture posture)
    {
        const double elbow = elbow_height(posture), hands = kind.installation.hands_above;
        return {std::max(kind.installation.half_height, elbow - work_height::LOWEST_BELOW_ELBOW - hands),
                elbow + work_height::HIGHEST_ABOVE_ELBOW - hands};
    }

    static BodyPlace place_of(const InstrumentKind& kind, Posture posture)
    {
        return posture == Posture::seated ? kind.installation.seated : kind.installation.standing;
    }

private:
    // from the player's back to the axis of an instrument right before them, its rim against their belly
    static double reach_out(const InstrumentKind& kind)
    {
        return AverageBody::metres(body::ABDOMINAL_DEPTH) + kind.installation.radius;
    }

    static bool at_lips(BodyPlace place)
    {
        return place == BodyPlace::seated_lips || place == BodyPlace::standing_lips;
    }

    // a player stands upright on the floor: only the way they face turns their stand
    static Pose level(const Pose& place) { return {{place.position.x, place.position.y, 0.0}, place.yaw}; }
};
} // namespace grms
