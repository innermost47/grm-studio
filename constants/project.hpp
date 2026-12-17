// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project's file (session/project/project_file.hpp): what it says it is, the version of its form (raised when a
// change could not be read by an older studio; a member added with its default does not raise it), its extension.
#pragma once

namespace grms::project
{
inline constexpr const char* FORMAT = "GRM Studio project";
inline constexpr int VERSION = 2; // 2: "instruments", each saying its kind (1: "hand_pans")
inline constexpr const char* EXTENSION = ".grms";
inline constexpr const char* UNTITLED = "Untitled";
inline constexpr int RECENT_MAX = 10; // projects the studio remembers having opened
} // namespace grms::project
