// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a step through a list of choices lands on (app/widgets/choice_stepper.hpp): a place held within the list, the
// place of a value among sorted choices, the place of a signature among those offered (constants/parts.hpp). No JUCE.
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "constants/parts.hpp"
#include "models/time_signature.hpp"

namespace grms::ui
{
struct ChoiceSteps
{
    // the choice `step` away from the one at `at` among `count`, held within them
    static std::size_t stepped(std::size_t count, std::size_t at, int step)
    {
        const auto to = static_cast<long long>(at) + step;
        return static_cast<std::size_t>(std::clamp(to, 0LL, static_cast<long long>(count) - 1));
    }

    // where `value` is among sorted `choices` (the first not below it, the last when all are)
    template <class Choices>
    static std::size_t place_of(const Choices& choices, int value)
    {
        const auto at = std::find_if(std::begin(choices), std::end(choices), [&](int c) { return c >= value; });
        return static_cast<std::size_t>(std::distance(std::begin(choices), at == std::end(choices) ? at - 1 : at));
    }

    // the value `step` away from `value` among sorted `choices`
    template <class Choices>
    static int stepped(const Choices& choices, int value, int step)
    {
        return *std::next(std::begin(choices),
                          static_cast<std::ptrdiff_t>(stepped(std::size(choices), place_of(choices, value), step)));
    }

    // the signature offered at `place`
    static TimeSignature signature(std::size_t place)
    {
        return {parts::SIGNATURES[place][0], parts::SIGNATURES[place][1]};
    }

    // where `signature` is among those offered (the first when it is not)
    static std::size_t place_of(const TimeSignature& signature)
    {
        for (std::size_t s = 0; s < std::size(parts::SIGNATURES); ++s)
            if (ChoiceSteps::signature(s) == signature)
                return s;
        return 0;
    }

    // the signature `step` away from `signature` among those offered
    static TimeSignature stepped(const TimeSignature& signature, int step)
    {
        return ChoiceSteps::signature(stepped(std::size(parts::SIGNATURES), place_of(signature), step));
    }
};
} // namespace grms::ui
