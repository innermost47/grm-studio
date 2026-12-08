// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The kit's second-order filter is GRM Hand Pan v0.2.3's, bit for bit: the Butterworth high-pass it designs at every
// cutoff (above the limit too), and what the filter gives for noise, after a reset as well.
#include <array>

#include "grm_hand_pan/core/biquad.hpp"
#include "kit/biquad.hpp"
#include "kit/butterworth.hpp"
#include "support/identical.hpp"
#include "support/sample_rates.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("reference_biquad");
    constexpr std::array<double, 9> CUTOFFS{20.0, 74.0, 440.0, 1418.0, 3000.0, 9000.0, 19000.0, 21600.0, 60000.0};
    const std::vector<double> input = test::noise(4096, 7);

    test::Identical coefficients, filtered;
    for (const double rate : test::SAMPLE_RATES)
        for (const double cutoff : CUTOFFS)
        {
            const BiquadCoefficients k = butterworth::high_pass(cutoff, rate);
            const grmh::BiquadCoefficients reference_k = grmh::high_pass(cutoff, rate);
            coefficients.compare(k.b0, reference_k.b0);
            coefficients.compare(k.b1, reference_k.b1);
            coefficients.compare(k.b2, reference_k.b2);
            coefficients.compare(k.a1, reference_k.a1);
            coefficients.compare(k.a2, reference_k.a2);

            Biquad filter;
            grmh::Biquad reference;
            for (int pass = 0; pass < 2; ++pass)
            {
                for (const double x : input)
                    filtered.compare(filter.process(k, x), reference.process(reference_k, x));
                filter.reset();
                reference.reset();
            }
        }
    coefficients.expect(report, "the high-pass designed at every cutoff and sample rate");
    filtered.expect(report, "the filtered noise, before and after a reset");
    return report.finish();
}
