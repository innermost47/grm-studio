// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Reads a head's impulse responses from a SOFA file (AES69, SimpleFreeFieldHRIR: two ears, one sample rate) with
// libmysofa. The positions are given in spherical coordinates whatever the file stores. A file that is not such a set
// is refused. Allocates: call it off the audio thread.
#pragma once

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#include <mysofa.h>

#include "models/hrir_set.hpp"

namespace grms
{
class SofaReader
{
public:
    static HrirSet load(const std::filesystem::path& file)
    {
        int error = MYSOFA_OK;
        const std::unique_ptr<MYSOFA_HRTF, decltype(&mysofa_free)> hrtf(mysofa_load(file.string().c_str(), &error),
                                                                         &mysofa_free);
        if (hrtf == nullptr || error != MYSOFA_OK)
            throw std::runtime_error("cannot read the SOFA file " + file.string() + " (libmysofa error " +
                                     std::to_string(error) + ")");
        if (const int invalid = mysofa_check(hrtf.get()); invalid != MYSOFA_OK)
            throw std::runtime_error(file.string() + " is not a SimpleFreeFieldHRIR set (libmysofa error " +
                                     std::to_string(invalid) + ")");
        if (hrtf->R != 2 || hrtf->DataSamplingRate.elements != 1)
            throw std::runtime_error(file.string() + " does not hold two ears at one sample rate");
        mysofa_tospherical(hrtf.get());
        return set_of(*hrtf);
    }

private:
    static HrirSet set_of(const MYSOFA_HRTF& hrtf)
    {
        HrirSet set;
        set.sample_rate = static_cast<double>(hrtf.DataSamplingRate.values[0]);
        set.length = hrtf.N;
        set.license = attribute(hrtf, "License");
        set.listener = attribute(hrtf, "ListenerShortName");
        set.description = attribute(hrtf, "Comment");

        const std::size_t count = hrtf.M, length = hrtf.N;
        set.positions.resize(count);
        set.left.resize(count * length);
        set.right.resize(count * length);
        const float* position = hrtf.SourcePosition.values; // azimuth, elevation, distance for each measurement
        const float* response = hrtf.DataIR.values;         // measurement, ear, tap
        for (std::size_t m = 0; m < count; ++m)
        {
            set.positions[m] = {position[3 * m], position[3 * m + 1], position[3 * m + 2]};
            std::copy_n(response + (2 * m) * length, length, set.left.begin() + static_cast<std::ptrdiff_t>(m * length));
            std::copy_n(response + (2 * m + 1) * length, length,
                        set.right.begin() + static_cast<std::ptrdiff_t>(m * length));
        }
        return set;
    }

    static std::string attribute(const MYSOFA_HRTF& hrtf, std::string name)
    {
        const char* value = mysofa_getAttribute(hrtf.attributes, name.data());
        return value != nullptr ? value : "";
    }
};
} // namespace grms
