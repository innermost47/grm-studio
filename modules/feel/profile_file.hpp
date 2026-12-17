// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel profile's file (constants/feel.hpp): JSON a person can read, in a GRM Studio envelope
// (kit/json_envelope.hpp), the profile inside (modules/feel/profile_json.hpp); saved whole or not at all
// (kit/text_file.hpp). A file of a newer form, of something else, or for another instrument is refused, saying why.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "constants/feel.hpp"
#include "kit/json_envelope.hpp"
#include "kit/text_file.hpp"
#include "models/feel/feel_profile.hpp"
#include "modules/feel/feel_instrument.hpp"
#include "modules/feel/profile_json.hpp"

namespace grms::feel
{
class ProfileFile
{
public:
    static std::string write(const FeelProfile& profile, const FeelInstrument& instrument)
    {
        return JsonEnvelope::write(PROFILE_FORMAT, PROFILE_VERSION, "profile", ProfileJson::of(profile, instrument));
    }

    static FeelProfile read(std::string_view text, const FeelInstrument& instrument)
    {
        return ProfileJson::profile(
            JsonEnvelope::read(text, PROFILE_FORMAT, PROFILE_VERSION, "Feel profile", "profile"), instrument);
    }

    static void save(const std::filesystem::path& path, const FeelProfile& profile, const FeelInstrument& instrument)
    {
        TextFile::save(path, write(profile, instrument));
    }

    static FeelProfile load(const std::filesystem::path& path, const FeelInstrument& instrument)
    {
        return read(TextFile::load(path), instrument);
    }
};
} // namespace grms::feel
