// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A series of values the studio computes, each against the one its reference computes: identical means the same bits
// (a sign of zero or a NaN payload included). The series reports once, with its first difference.
#pragma once

#include <bit>
#include <cstdint>
#include <cstdio>
#include <string>

#include "support/test_report.hpp"

namespace grms::test
{
class Identical
{
public:
    void compare(double studio, double reference)
    {
        if (std::bit_cast<std::uint64_t>(studio) != std::bit_cast<std::uint64_t>(reference) && differences_++ == 0)
        {
            first_index_ = count_;
            first_studio_ = studio;
            first_reference_ = reference;
        }
        ++count_;
    }

    void compare(int studio, int reference) { compare(static_cast<double>(studio), static_cast<double>(reference)); }

    // one check: every value compared, and none differs
    bool expect(TestReport& report, const std::string& what) const
    {
        char detail[200];
        if (differences_ == 0)
            std::snprintf(detail, sizeof detail, " (%ld values, bit for bit)", count_);
        else
            std::snprintf(detail, sizeof detail, " (%ld of %ld values differ, first #%ld: %a, reference %a)",
                          differences_, count_, first_index_, first_studio_, first_reference_);
        return report.expect(count_ > 0 && differences_ == 0, what + detail);
    }

private:
    long count_ = 0, differences_ = 0, first_index_ = 0;
    double first_studio_ = 0.0, first_reference_ = 0.0;
};
} // namespace grms::test
