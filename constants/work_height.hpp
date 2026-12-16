// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How high the hands work, against the elbow (Anthony, 16/12/2026: "a height humanly acceptable"). Source:
//   [PH06]   S. Pheasant, C. M. Haslegrave, "Bodyspace: Anthropometry, Ergonomics and the Design of Work", 3rd ed.,
//            Taylor & Francis (2006), as given by CRE-MSD (University of Waterloo), "Standing Workstation Height for
//            Manual Tasks", MSD Prevention Guideline for Ontario: a work surface for heavy tasks (downward forces)
//            10 to 25 cm below the elbow, for light tasks 5 to 10 cm below, for precision tasks 5 to 10 cm above
//            (the forearms then supported); the hands near the surface.
// What a player plays stays between the lowest of the heavy tasks and the highest of the precision ones (a choice:
// a hand pan struck from above is a light task, played anywhere a human would still play it).
#pragma once

namespace grms::work_height
{
inline constexpr double LOWEST_BELOW_ELBOW = 0.25; // m [PH06] heavy tasks, at most
inline constexpr double HIGHEST_ABOVE_ELBOW = 0.10; // m [PH06] precision tasks, at most
} // namespace grms::work_height
