// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the pressure of one sample at the listener (full scale), heard as one and in two channels
struct Pressure
{
    double mono = 0.0, left = 0.0, right = 0.0;
};
} // namespace grms::handpan
