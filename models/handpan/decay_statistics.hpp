// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// T60 statistics of the three strongest modes of a group of tone fields (seconds)
struct DecayStatistics
{
    const char* group;
    double mean;
    double standard_deviation;
    double min;
    double max;
};
} // namespace grms::handpan
