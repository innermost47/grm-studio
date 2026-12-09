// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/measured.hpp"

namespace grms
{
// one finger strike, as the strike network solves it (modules/exciters/finger/strike_network.hpp)
struct FingerStrike
{
    double velocity;         // m/s, the fingertip at contact
    Measured contact_time;   // s, the pulp's force transient
    Measured impulse;        // N s, the momentum the finger gives the body
    Measured peak_force;     // N
    Measured pulp_stiffness; // N/m
    Measured restitution;    // the share of the finger's velocity that bounces back
    Measured pulp_hardening; // 1/m, b in k = b F: how much stiffer the pulp gets per newton
};
} // namespace grms
