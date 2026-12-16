// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A JSON value (RFC 8259): null, a boolean, a number, a text, an array, or an object whose members keep the order
// they were set in (a file written twice reads the same). Built with the named makers, read with the as_ accessors,
// which throw JsonError when the value is of another kind. Numbers are doubles: integers are exact up to 2^53.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "kit/json_error.hpp"

namespace grms
{
class JsonValue
{
public:
    enum class Kind
    {
        null,
        boolean,
        number,
        text,
        array,
        object
    };

    JsonValue() = default; // null

    static JsonValue of(bool value)
    {
        JsonValue made(Kind::boolean);
        made.boolean_ = value;
        return made;
    }
    static JsonValue of(double value)
    {
        JsonValue made(Kind::number);
        made.number_ = value;
        return made;
    }
    static JsonValue of(std::string value)
    {
        JsonValue made(Kind::text);
        made.text_ = std::move(value);
        return made;
    }
    static JsonValue array() { return JsonValue(Kind::array); }
    static JsonValue object() { return JsonValue(Kind::object); }

    Kind kind() const { return kind_; }

    // an array's next item
    JsonValue& push(JsonValue item)
    {
        expect(Kind::array);
        items_.push_back(std::move(item));
        return *this;
    }

    // an object's member, set once (the member set again keeps its place)
    JsonValue& set(std::string key, JsonValue value)
    {
        expect(Kind::object);
        for (auto& member : members_)
            if (member.first == key)
            {
                member.second = std::move(value);
                return *this;
            }
        members_.emplace_back(std::move(key), std::move(value));
        return *this;
    }

    bool as_bool() const
    {
        expect(Kind::boolean);
        return boolean_;
    }
    double as_number() const
    {
        expect(Kind::number);
        return number_;
    }
    const std::string& as_text() const
    {
        expect(Kind::text);
        return text_;
    }
    const std::vector<JsonValue>& items() const
    {
        expect(Kind::array);
        return items_;
    }
    const std::vector<std::pair<std::string, JsonValue>>& members() const
    {
        expect(Kind::object);
        return members_;
    }

    // an object's member, or null when it has none of that name
    const JsonValue* find(std::string_view key) const
    {
        expect(Kind::object);
        for (const auto& member : members_)
            if (member.first == key)
                return &member.second;
        return nullptr;
    }

    // an object's member, which it must have
    const JsonValue& at(std::string_view key) const
    {
        if (const JsonValue* member = find(key))
            return *member;
        throw JsonError("no \"" + std::string(key) + "\"");
    }

    static const char* name(Kind kind)
    {
        switch (kind)
        {
        case Kind::null: return "null";
        case Kind::boolean: return "a boolean";
        case Kind::number: return "a number";
        case Kind::text: return "a text";
        case Kind::array: return "an array";
        case Kind::object: return "an object";
        }
        return "?";
    }

    bool operator==(const JsonValue&) const = default;

private:
    explicit JsonValue(Kind kind) : kind_(kind) {}

    void expect(Kind kind) const
    {
        if (kind_ != kind)
            throw JsonError(std::string(name(kind)) + " expected, " + name(kind_) + " found");
    }

    Kind kind_ = Kind::null;
    bool boolean_ = false;
    double number_ = 0.0;
    std::string text_;
    std::vector<JsonValue> items_;
    std::vector<std::pair<std::string, JsonValue>> members_;
};
} // namespace grms
