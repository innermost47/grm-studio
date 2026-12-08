// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The coupling finder is GRM Hand Pan v0.2.3's, bit for bit: the pairs of modes every scale's fields exchange, at
// every sample rate, at the calibrated coupling rate and far above it, where there are more pairs than the audio
// thread holds, kept strongest first.
#include <algorithm>
#include <memory>
#include <vector>

#include "grm_hand_pan/constants/sympathy.hpp"
#include "grm_hand_pan/core/couplings.hpp"
#include "modules/couplings/coupling_finder.hpp"
#include "support/identical.hpp"
#include "support/reference_models.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr std::size_t CAPACITY = grmh::MAX_COUPLINGS;

std::vector<std::vector<double>> mode_frequencies(const std::vector<grmh::ToneField>& fields)
{
    std::vector<std::vector<double>> bodies;
    for (const grmh::ToneField& field : fields)
    {
        std::vector<double>& body = bodies.emplace_back();
        for (const grmh::Mode& mode : field.modes)
            body.push_back(mode.frequency.value);
    }
    return bodies;
}

void compare(test::Identical& same, const ModeCouplings<CAPACITY>& studio, const grmh::SoundModel& reference)
{
    same.compare(studio.count, reference.coupling_count);
    for (std::size_t i = 0; i < CAPACITY; ++i)
    {
        const ModeCoupling& c = studio.pairs[i];
        const grmh::Coupling& r = reference.couplings[i];
        same.compare(c.body_a, r.field_a);
        same.compare(c.mode_a, r.mode_a);
        same.compare(c.body_b, r.field_b);
        same.compare(c.mode_b, r.mode_b);
        same.compare(c.cos_angle, r.cos_angle);
        same.compare(c.sin_angle, r.sin_angle);
    }
}
} // namespace

int main()
{
    test::TestReport report("reference_couplings");
    const double coupling_rate = grmh::calibration().coupling_rate;
    auto reference = std::make_unique<grmh::SoundModel>();

    test::Identical pairs;
    int most = 0;
    for (const grmh::Scale& scale : grmh::SCALES)
    {
        const std::vector<grmh::ToneField> fields = test::reference_fields(scale.notes());
        const auto bodies = mode_frequencies(fields);
        for (const double rate : test::SAMPLE_RATES)
            for (const double factor : {0.0, 1.0, 10.0, 100.0, 1000.0})
            {
                *reference = grmh::SoundModel{};
                grmh::find_couplings(fields, factor * coupling_rate, rate, *reference);
                compare(pairs,
                        find_couplings<CAPACITY>(bodies, factor * coupling_rate, grmh::SYMPATHY_MIN_EXCHANGE, rate),
                        *reference);
                most = std::max(most, reference->coupling_count);
            }
    }
    pairs.expect(report, "every scale at every sample rate: no coupling, the calibrated one, up to a thousand times it");
    report.expect(most == static_cast<int>(CAPACITY), "the strongest couplings fill the audio thread's pairs");
    return report.finish();
}
