// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where each head of SADIE II lies, at each rate it is published at (constants/hrtf.hpp): <root>/D1_HRIR_SOFA/
// D1_48K_24bit_256tap_FIR_SOFA.sofa... A rate the set was not published at has no file: the set is then resampled.
#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

#include "constants/hrtf.hpp"
#include "models/listener_head.hpp"

namespace grms
{
class HeadFiles
{
public:
    explicit HeadFiles(std::filesystem::path root) : root_(std::move(root)) {}

    // the file of `head` measured at `sample_rate`, if the set has one
    std::optional<std::filesystem::path> at(ListenerHead head, double sample_rate) const
    {
        for (std::size_t r = 0; r < hrtf::SADIE2_SAMPLE_RATES.size(); ++r)
            if (hrtf::SADIE2_SAMPLE_RATES[r] == sample_rate)
            {
                const std::string name(hrtf::SADIE2_HEADS[static_cast<std::size_t>(head)]);
                return root_ / (name + std::string(hrtf::SADIE2_HEAD_FOLDER)) /
                       (name + std::string(hrtf::SADIE2_RATE_FILES[r]));
            }
        return std::nullopt;
    }

private:
    std::filesystem::path root_;
};
} // namespace grms
