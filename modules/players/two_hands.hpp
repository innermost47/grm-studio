// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's two hands on the audio thread, one striking finger each: when each last touched the instrument, whether
// it can touch it again (a finger needs 1 / tap rate between two strikes, constants/finger.hpp), which touched last.
// Times are samples of the instrument's own clock. Nothing allocated.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

#include "models/hand.hpp"

namespace grms
{
class TwoHands
{
public:
    static Hand other(Hand hand) { return hand == Hand::left ? Hand::right : Hand::left; }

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

    // whether `hand` can touch at sample `now`, `recovery` samples at least after its last touch
    bool ready(Hand hand, std::int64_t now, std::int64_t recovery) const
    {
        const std::int64_t last = touched_[index(hand)];
        return last == NEVER || now - last >= recovery;
    }

    // `hand` touches at sample `now`
    void touch(Hand hand, std::int64_t now)
    {
        touched_[index(hand)] = now;
        last_ = hand;
    }

    // the hand that touched last, if any did
    std::optional<Hand> last() const { return last_; }

private:
    static constexpr std::int64_t NEVER = std::numeric_limits<std::int64_t>::min();

    static std::size_t index(Hand hand) { return hand == Hand::left ? 0 : 1; }

    std::array<std::int64_t, 2> touched_{NEVER, NEVER};
    std::optional<Hand> last_;
};
} // namespace grms
