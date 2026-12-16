// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a JSON text or value could not give (kit/json_text.hpp, kit/json_value.hpp): the text malformed (at its line),
// or a value of another kind than the one asked.
#pragma once

#include <stdexcept>
#include <string>

namespace grms
{
class JsonError : public std::runtime_error
{
public:
    explicit JsonError(const std::string& what) : std::runtime_error(what) {}
};
} // namespace grms
