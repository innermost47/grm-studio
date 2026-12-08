// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instruments of the reference, GRM Hand Pan v0.2.3 (cmake/handpan_reference.cmake), its modules compared against
// the studio's. A complete reference model takes seconds to solve (each field's strike table): a module that only
// reads the fields compares on the fields alone, solved for every scale; the few complete models are kept for what
// reads the sound.
#pragma once

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "grm_hand_pan/constants/scales.hpp"
#include "grm_hand_pan/core/instrument.hpp"

namespace grms::test
{
// the tone fields of an instrument tuned to `notes`, mistuned as calibrated: what a reference model holds
inline std::vector<grmh::ToneField> reference_fields(const std::vector<int>& notes)
{
    std::vector<grmh::ToneField> fields;
    for (const int note : notes)
        fields.push_back(grmh::solve_tone_field(grmh::Model::note_frequency(note)));
    grmh::apply_mistuning(fields, grmh::INSTRUMENT_SEED_DEFAULT, grmh::calibration().mistuning_spread);
    return fields;
}

// a complete reference model: a scale (by its name), free or on the lap, at a sample rate
inline grmh::Model reference_model(std::string_view scale, bool on_lap, double sample_rate)
{
    const auto found = std::find_if(grmh::SCALES.begin(), grmh::SCALES.end(),
                                    [&](const grmh::Scale& s) { return scale == s.name; });
    if (found == grmh::SCALES.end())
        throw std::invalid_argument("the reference has no scale " + std::string(scale));
    grmh::Settings settings;
    settings.notes = found->notes();
    settings.on_lap = on_lap;
    return grmh::solve_instrument(settings, sample_rate);
}
} // namespace grms::test
