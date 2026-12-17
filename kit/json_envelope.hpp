// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A GRM Studio file in JSON (a project, a Feel profile): it says first what it is and the version of its form, then
// holds its content under one member. Read back, a file of something else, or of a newer form, is refused rather than
// half read (JsonError, saying why); an older form is the reader's to accept.
#pragma once

#include <string>
#include <string_view>
#include <utility>

#include "kit/json_error.hpp"
#include "kit/json_text.hpp"
#include "kit/json_value.hpp"

namespace grms
{
class JsonEnvelope
{
public:
    // `member`: where its content is
    static std::string write(std::string_view format, int version, const std::string& member, JsonValue content)
    {
        return JsonText::write(JsonValue::object()
                                   .set("format", JsonValue::of(std::string(format)))
                                   .set("version", JsonValue::of(static_cast<double>(version)))
                                   .set(member, std::move(content)));
    }

    // the content of a file of this format, of a form `version` or older; `what`: the thing it holds, for a person
    // ("project")
    static JsonValue read(std::string_view text, std::string_view format, int version, const std::string& what,
                          std::string_view member)
    {
        JsonValue file = JsonText::parse(text);
        if (file.kind() != JsonValue::Kind::object || file.find("format") == nullptr ||
            file.at("format").kind() != JsonValue::Kind::text || file.at("format").as_text() != format)
            throw JsonError("not a GRM Studio " + what);
        const JsonValue* written = file.find("version");
        if (written == nullptr || written->kind() != JsonValue::Kind::number || written->as_number() < 1.0)
            throw JsonError("a " + what + " with no version");
        if (written->as_number() > version)
            throw JsonError("a " + what + " saved by a newer GRM Studio (its form " +
                            std::to_string(static_cast<long long>(written->as_number())) + ", this studio reads " +
                            std::to_string(version) + ")");
        return file.at(member);
    }
};
} // namespace grms
