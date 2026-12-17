// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a stretch dragged on a roll of Feel lanes falls (models/ui/knot_span.hpp), with no JUCE: whole beats of the
// part's signature, from the one the drag started in to the one it reached, at least one; a click alone chooses the
// bar it falls in. Beats are counted in quarter notes from the part's start (modules/feel: KNOTS_PER_BEAT a quarter).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "constants/feel.hpp"
#include "constants/parts.hpp"
#include "models/time_signature.hpp"
#include "models/ui/knot_span.hpp"

namespace grms::ui
{
class LaneSpan
{
public:
    // the beats between `from` and `to` (either way round), in a part `beats` long
    static KnotSpan between(double from, double to, TimeSignature signature, double beats)
    {
        return snapped(std::min(from, to), std::max(from, to), beat(signature), beats);
    }

    // the bar `at` falls in
    static KnotSpan bar(double at, TimeSignature signature, double beats)
    {
        const double bar = beat(signature) * signature.numerator;
        const double first = std::floor(std::clamp(at, 0.0, beats) / bar) * bar;
        return snapped(first, first + bar, bar, beats);
    }

private:
    // a beat of the signature, in quarter notes
    static double beat(TimeSignature signature) { return parts::QUARTER_NOTE / signature.denominator; }

    // from the step `low` is in to the step `high` reaches, at least one step, within the part
    static KnotSpan snapped(double low, double high, double step, double beats)
    {
        const double last = std::floor(beats / step) * step; // the part's last whole step
        const double first = std::min(std::floor(std::clamp(low, 0.0, beats) / step) * step, last - step);
        const double end = std::clamp(std::ceil(std::clamp(high, 0.0, beats) / step) * step, first + step, last);
        const auto knot = [](double at) { return static_cast<std::size_t>(std::lround(at * feel::KNOTS_PER_BEAT)); };
        return first < end ? KnotSpan{knot(first), knot(end) - knot(first)} : KnotSpan{};
    }
};
} // namespace grms::ui
