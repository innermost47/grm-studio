// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The filters that turn a room network's two reverberations r1, r2 into what each ear hears ([MF09] eq. (2),
// constants/room_tail.hpp, scene/listener/tail_ears_design.hpp): left = first_left * r1 + second_left * r2, right =
// first_right * r1 + second_right * r2. For r1, r2 uncorrelated and of equal power they are h_L a, h_L b, h_R b, h_R a,
// [MF09]'s mix seen in a basis turned by 45 degrees; the network's own correlation is accounted for in them. All four
// have the same linear phase: they delay the tail by `latency` samples.
#pragma once

#include <vector>

namespace grms
{
struct TailEars
{
    std::vector<float> first_left, second_left, first_right, second_right;
    double latency = 0.0; // samples

    bool operator==(const TailEars&) const = default;
};
} // namespace grms
