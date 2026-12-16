// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A dimension of the body as an anthropometric survey publishes it: the median and the standard deviation of the men
// and of the women measured (constants/body.hpp), in the survey's unit.
#pragma once

namespace grms
{
struct BodyDimension
{
    double men_median;
    double men_sd;
    double women_median;
    double women_sd;
};
} // namespace grms
