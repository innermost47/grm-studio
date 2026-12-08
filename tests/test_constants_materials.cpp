// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The spreads of the materials cover what their sources publish.
#include "constants/materials.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::materials;

int main()
{
    test::TestReport report("constants_materials");
    report.expect(STEEL_YOUNG_MODULUS.low() <= STEEL_YOUNG_MODULUS_LOW &&
                      STEEL_YOUNG_MODULUS.high() >= STEEL_YOUNG_MODULUS_HIGH,
                  "the steel's Young modulus covers 205-210 GPa [EC3]");
    report.expect(STEEL_DENSITY.low() <= STEEL_DENSITY_LOW && STEEL_DENSITY.high() >= STEEL_DENSITY_HIGH,
                  "the steel's density covers 7850-8000 kg/m3 [EC3]");
    report.expect(STEEL_POISSON_RATIO.value == 0.30 && STEEL_POISSON_RATIO.spread > 0.0,
                  "the steel's Poisson ratio is the standard's 0.30, with a spread [EC3]");
    return report.finish();
}
