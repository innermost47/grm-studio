// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The sympathy of the instruments of a room through its air (session/sympathy/air_sympathy.hpp): a choice, not a
// measurement.
#pragma once

namespace grms::air_sympathy
{
// a pair of modes is kept when one drives the other to this much of its own amplitude at least, held steady (|kappa|
// over the detuning and the driven mode's decay): -80 dB, below anything heard over the mode that drives it
inline constexpr double TRANSFER_MIN = 1e-4;
} // namespace grms::air_sympathy
