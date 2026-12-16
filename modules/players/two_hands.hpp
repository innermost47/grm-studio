// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's two hands on the audio thread, one striking finger each: when each last touched the instrument, whether
// it can touch it again (a finger needs 1 / tap rate between two strikes, constants/finger.hpp; a finger held on the
// instrument strikes nothing until it lifts), where each touched last (its travel to the next target,
// modules/players/hand_travel.hpp), which touched last.
// Times are samples of the instrument's own clock. Nothing allocated.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

#include "models/hand.hpp"
#include "models/limb.hpp"
#include "models/limb_set.hpp"
#include "models/vector3.hpp"

namespace grms
{
class TwoHands
{
public:
    static Hand other(Hand hand) { return hand == Hand::left ? Hand::right : Hand::left; }

    // the limb of the body that `hand` is (models/limb.hpp)
    static constexpr Limb limb(Hand hand) { return hand == Hand::left ? Limb::left_hand : Limb::right_hand; }

    // both hands, as limbs
    static constexpr LimbSet limbs() { return {Limb::left_hand, Limb::right_hand}; }

    static Hand strong(Handedness handedness)
    {
        return handedness == Handedness::right_handed ? Hand::right : Hand::left;
    }

    // the hand a gesture asks for, if it asks for one
    static std::optional<Hand> chosen(HandChoice choice)
    {
        if (choice == HandChoice::automatic)
            return std::nullopt;
        return choice == HandChoice::left ? Hand::left : Hand::right;
    }

    // whether `hand` can touch at sample `now`: holding nothing, `recovery` samples at least after its last touch
    bool ready(Hand hand, std::int64_t now, std::int64_t recovery) const
    {
        return !holding(hand) && now >= ready_at(hand, recovery);
    }

    // the first sample `hand` has recovered at (whatever it holds)
    std::int64_t ready_at(Hand hand, std::int64_t recovery) const
    {
        const std::int64_t last = touched_[index(hand)];
        return last == NEVER ? NEVER : last + recovery;
    }

    // `hand`'s finger stays on the instrument until released
    void hold(Hand hand) { held_[index(hand)] = true; }
    void release(Hand hand) { held_[index(hand)] = false; }
    bool holding(Hand hand) const { return held_[index(hand)]; }

    // `hand` touches at sample `now`, at `where` in the room if it is known
    void touch(Hand hand, std::int64_t now, std::optional<Vector3> where = std::nullopt)
    {
        touched_[index(hand)] = now;
        where_[index(hand)] = where;
        last_ = hand;
    }

    // where `hand` touched last, if it is known
    std::optional<Vector3> where(Hand hand) const { return where_[index(hand)]; }

    // the hand that touched last, if any did
    std::optional<Hand> last() const { return last_; }

private:
    static constexpr std::int64_t NEVER = std::numeric_limits<std::int64_t>::min();

    static std::size_t index(Hand hand) { return hand == Hand::left ? 0 : 1; }

    std::array<std::int64_t, 2> touched_{NEVER, NEVER};
    std::array<bool, 2> held_{};
    std::array<std::optional<Vector3>, 2> where_{};
    std::optional<Hand> last_;
};
} // namespace grms
