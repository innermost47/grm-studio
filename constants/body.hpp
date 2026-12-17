// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The body of a player, where a stand installs around it (session/players/stand_installer.hpp). Sources:
//   [G14]    C. C. Gordon et al., "2012 Anthropometric Survey of U.S. Army Personnel: Methods and Summary Statistics",
//            NATICK/TR-15/007 (2014), as tabled by The Ergonomics Center (NC State University), "Anthropometric Data
//            for U.S. Adults (all dimensions in inches)" (11/2024): the median and standard deviation of men and of
//            women, each row below written as published (men median, men SD, women median, women SD).
// A player of the studio is no one in particular: each dimension is that of the men and the women measured taken
// together, half and half (modules/players/average_body.hpp), its spread the whole population's (a choice).
#pragma once

#include "models/body_dimension.hpp"

namespace grms::body
{
inline constexpr double METRES_PER_INCH = 0.0254; // exact, by definition

// seated (the seat as high as the back of the knee, the thighs level: a choice)
inline constexpr BodyDimension POPLITEAL_HEIGHT{16.93, 0.98, 15.24, 0.93};       // in [G14] floor to the knee's back
inline constexpr BodyDimension THIGH_CLEARANCE{7.09, 0.61, 6.57, 0.55};          // in [G14] seat to the thigh's top
inline constexpr BodyDimension SITTING_SHOULDER_HEIGHT{23.74, 1.21, 22.20, 1.10}; // in [G14] seat to the shoulder
inline constexpr BodyDimension SITTING_ELBOW_HEIGHT{9.69, 1.13, 9.17, 1.03};      // in [G14] seat to the elbow
inline constexpr BodyDimension SITTING_EYE_HEIGHT{31.65, 1.31, 29.45, 1.20}; // in [G14] seat to the eyes
// standing
inline constexpr BodyDimension EYE_HEIGHT{64.57, 2.62, 59.72, 2.43};      // in [G14] floor to the eyes
inline constexpr BodyDimension HIP_HEIGHT{35.39, 1.94, 33.23, 1.76};      // in [G14] floor to the hip
inline constexpr BodyDimension SHOULDER_HEIGHT{56.65, 2.49, 52.44, 2.29}; // in [G14] floor to the shoulder
inline constexpr BodyDimension ELBOW_HEIGHT{42.64, 1.97, 39.45, 1.79};    // in [G14] floor to the elbow, arm hanging
// either way
inline constexpr BodyDimension ABDOMINAL_DEPTH{9.88, 1.47, 8.94, 1.24};   // in [G14] the back to the belly's front
inline constexpr BodyDimension SHOULDER_BREADTH{16.34, 0.75, 14.37, 0.72}; // in [G14] biacromial
inline constexpr BodyDimension UPPER_LIMB_LENGTH{30.94, 1.53, 28.35, 1.47}; // in [G14] shoulder to the fingertips

// ---- choices: where the lips are, what stands beside what in a stand
// from the eyes down to the lips (where a wind instrument meets the player): [G14] measures neither the lips nor the
// face's lower part, and no published vertical eyes-to-lips distance was found (Farkas's atlas may hold one): a choice
inline constexpr double LIPS_BELOW_EYES = 0.07; // m
// between two instruments of a stand side by side, rim to rim (room for the hand between them)
inline constexpr double STAND_GAP = 0.05; // m
// between two players side by side, place to place (room for a stand each, and the arms between them); a player kept
// half that from the walls
inline constexpr double PLAYERS_APART = 1.5; // m
} // namespace grms::body
