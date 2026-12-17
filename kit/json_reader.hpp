// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Reading and writing a GRM Studio file's JSON (a project, a Feel profile), every value checked: a value out of its
// range, of another kind, or a name that is not one refuse the whole file (JsonError, saying where:
// "hand_pans[0].parts[1].pattern.hits[3].field"). A member missing takes its default, so a file stays readable when
// its form grows; enums are written by name. The readers of a form derive from it.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "kit/json_error.hpp"
#include "kit/json_value.hpp"

namespace grms
{
class JsonReader
{
protected:
    // ---- written

    static JsonValue whole(long long value) { return JsonValue::of(static_cast<double>(value)); }

    template <typename E, std::size_t N>
    static JsonValue name(E value, const std::array<std::pair<E, const char*>, N>& names)
    {
        for (const auto& [known, spelled] : names)
            if (known == value)
                return JsonValue::of(std::string(spelled));
        throw JsonError("a value with no name");
    }

    // ---- read

    // what `read` gives, its errors said inside `where`
    template <typename Read>
    static auto inside(const std::string& where, Read&& read) -> decltype(read())
    {
        try
        {
            return read();
        }
        catch (const JsonError& e)
        {
            const std::string what = e.what();
            const bool joined = what.starts_with("[") || what.starts_with(".") || what.starts_with(":");
            throw JsonError(where + (joined ? "" : ".") + what);
        }
    }

    // an object's member, or an empty object (every member then at its default) when it has none
    static const JsonValue& member(const JsonValue& object, const char* key)
    {
        static const JsonValue none = JsonValue::object();
        const JsonValue* found = object.find(key);
        return found != nullptr ? *found : none;
    }

    static double number(const JsonValue& object, const char* key, double fallback, double min, double max)
    {
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return fallback;
        return inside(key, [&] {
            const double value = found->as_number();
            if (value < min || value > max)
                throw JsonError(": " + std::to_string(value) + " out of [" + std::to_string(min) + ", " +
                                std::to_string(max) + "]");
            return value;
        });
    }

    static long long integer(const JsonValue& value, long long min, long long max)
    {
        const double number = value.as_number();
        if (std::floor(number) != number || number < static_cast<double>(min) || number > static_cast<double>(max))
            throw JsonError(": " + std::to_string(number) + " is not a whole number in [" + std::to_string(min) +
                            ", " + std::to_string(max) + "]");
        return static_cast<long long>(number);
    }

    static long long integer(const JsonValue& object, const char* key, long long fallback, long long min,
                             long long max)
    {
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return fallback;
        return inside(key, [&] { return integer(*found, min, max); });
    }

    static int small(const JsonValue& object, const char* key, int fallback, int min, int max)
    {
        return static_cast<int>(integer(object, key, fallback, min, max));
    }

    static bool boolean(const JsonValue& object, const char* key, bool fallback)
    {
        const JsonValue* found = object.find(key);
        return found == nullptr ? fallback : inside(key, [&] { return found->as_bool(); });
    }

    static std::string text(const JsonValue& object, const char* key, const std::string& fallback)
    {
        const JsonValue* found = object.find(key);
        return found == nullptr ? fallback : inside(key, [&] { return found->as_text(); });
    }

    template <typename E, std::size_t N>
    static E choice(const JsonValue& object, const char* key, E fallback,
                    const std::array<std::pair<E, const char*>, N>& names)
    {
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return fallback;
        return inside(key, [&] { return spelled(*found, names); });
    }

    // the value `names` spells as `value`
    template <typename E, std::size_t N>
    static E spelled(const JsonValue& value, const std::array<std::pair<E, const char*>, N>& names)
    {
        const std::string& spelling = value.as_text();
        for (const auto& [known, spelled_as] : names)
            if (spelling == spelled_as)
                return known;
        throw JsonError(": \"" + spelling + "\" is not one of its names");
    }

    // an array member's items, each read inside "key[i]" (none when it is missing)
    template <typename T, typename Read>
    static std::vector<T> list(const JsonValue& object, const char* key, Read&& read)
    {
        std::vector<T> out;
        const JsonValue* found = object.find(key);
        if (found == nullptr)
            return out;
        inside(key, [&] {
            const std::vector<JsonValue>& items = found->items();
            for (std::size_t i = 0; i < items.size(); ++i)
                out.push_back(inside("[" + std::to_string(i) + "]", [&] { return read(items[i]); }));
            return 0;
        });
        return out;
    }

};
} // namespace grms
