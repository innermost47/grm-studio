// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The last successful solve of a solver worker: the settings asked for and the model they gave.
#pragma once

namespace grms
{
template <class Settings, class Model>
struct Solved
{
    Settings settings;
    Model model;
};
} // namespace grms
