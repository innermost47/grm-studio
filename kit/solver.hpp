// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a solver worker runs: settings in, a model (plain data the audio thread plays) out.
#pragma once

#include "models/solved.hpp"

namespace grms
{
template <class Settings, class Model>
class Solver
{
public:
    virtual ~Solver() = default;

    // solves the model these settings ask for, on the worker's thread (allocating freely). The last successful solve
    // is given (null before the first, or after a failure) so that only the parts whose inputs changed are solved
    // again. Throws when the settings cannot be solved.
    virtual Model solve(const Settings& settings, const Solved<Settings, Model>* last) = 0;
};
} // namespace grms
