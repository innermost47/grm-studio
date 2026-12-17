// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Why an instrument of the catalogue cannot be added to a stand (models/admission.hpp), told under the button that
// would add it: the player's body (the demand no limb is left for, or out of reach), or the room (the points this
// machine hears).
#pragma once

#include <cstddef>

#include <juce_core/juce_core.h>

#include "models/admission.hpp"
#include "models/instrument_kind.hpp"

namespace grms::ui
{
class AdmissionText
{
public:
    // empty when admitted; `capacity` the points the machine hears
    static juce::String of(const Admission& admission, const InstrumentKind& kind, std::size_t capacity)
    {
        const juce::String name = juce::String(kind.name).toLowerCase();
        switch (admission.refused)
        {
        case Admission::Refused::none:
            return {};
        case Admission::Refused::body:
            return "No limb left: a " + name + " " + juce::String(kind.demands[admission.demand].what);
        case Admission::Refused::reach:
            return "Out of reach: another " + name + " would stand behind the player's shoulders";
        case Admission::Refused::room:
            return "No room for a " + name + ": this machine hears " + juce::String(static_cast<int>(capacity)) +
                   " points";
        }
        return {};
    }
};
} // namespace grms::ui
