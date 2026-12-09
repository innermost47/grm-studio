// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The resting finger is GRM Hand Pan v0.2.3's, bit for bit: the decay it adds at a mode's antinode, and what it leaves
// of each mode per sample, given the shapes of the reference's fields at every place of a field and beyond its rim.
#include <array>
#include <cstddef>
#include <numbers>

#include "grm_hand_pan/core/resting_finger.hpp"
#include "modules/exciters/finger/finger_tables.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "support/identical.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("reference_resting_finger");
    constexpr std::size_t MODES = grmh::FIELD_MODES;
    const double hardening = FingerTables::strikes()[64].pulp_hardening.value;

    test::Identical decay;
    grmh::FieldSound field;
    for (std::size_t m = 0; m < MODES; ++m)
    {
        const double angular_frequency = 2.0 * std::numbers::pi * 147.0 * static_cast<double>(m + 1);
        for (const double mass : {0.05, 0.17, 0.4}) // kg
        {
            const double share = grmh::FieldShapes::mass_shares()[m];
            decay.compare(RestingFinger::antinode_decay(angular_frequency, mass, share, hardening),
                          grmh::RestingFinger::antinode_decay(angular_frequency, mass, share, hardening));
            field.rest_decay[m] = RestingFinger::antinode_decay(angular_frequency, mass, share, hardening);
        }
    }
    decay.expect(report, "the decay a finger adds at each mode's antinode");

    test::Identical keep;
    for (const double rate : test::SAMPLE_RATES)
        for (int i = -6; i <= 6; ++i)
            for (int j = -6; j <= 6; ++j)
            {
                const grmh::FieldPoint point{0.18 * i, 0.18 * j}; // the field, its rim and beyond
                std::array<double, MODES> shapes{};
                for (std::size_t m = 0; m < MODES; ++m)
                    shapes[m] = grmh::FieldShapes::of_mode(m, point);
                const auto studio = RestingFinger::keep_per_sample(field.rest_decay, shapes, rate);
                const auto reference = grmh::RestingFinger::keep_per_sample(field, point, rate);
                for (std::size_t m = 0; m < MODES; ++m)
                    keep.compare(studio[m], reference[m]);
            }
    keep.expect(report, "what each mode keeps per sample, everywhere on the field, at every sample rate");
    return report.finish();
}
