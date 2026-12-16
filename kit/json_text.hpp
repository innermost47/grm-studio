// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A JSON value written as text, and read back (RFC 8259). Written for people to read: two spaces per level, a container
// holding only scalars on one line (a hit of a part, a position). Numbers are written in the shortest form that reads
// back to the same double (std::to_chars), so a value written then read is the same to the last bit; a number that is
// not finite has no JSON form and is refused. Read: UTF-8, \u escapes (surrogate pairs too), nested at most
// MAX_DEPTH deep; a malformed text throws JsonError, which says at which line.
#pragma once

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>

#include "kit/json_error.hpp"
#include "kit/json_value.hpp"

namespace grms
{
class JsonText
{
public:
    static constexpr int MAX_DEPTH = 64;

    static std::string write(const JsonValue& value)
    {
        std::string out;
        write(value, 0, out);
        out += '\n';
        return out;
    }

    static JsonValue parse(std::string_view text)
    {
        Reader reader{text};
        reader.skip_space();
        JsonValue value = reader.value(0);
        reader.skip_space();
        if (reader.at < text.size())
            reader.fail("text after the value");
        return value;
    }

private:
    static bool scalar(const JsonValue& value)
    {
        return value.kind() != JsonValue::Kind::array && value.kind() != JsonValue::Kind::object;
    }

    static bool flat(const JsonValue& value)
    {
        if (value.kind() == JsonValue::Kind::array)
        {
            for (const JsonValue& item : value.items())
                if (!scalar(item))
                    return false;
            return true;
        }
        for (const auto& member : value.members())
            if (!scalar(member.second))
                return false;
        return true;
    }

    static void indent(int depth, std::string& out) { out.append(static_cast<std::size_t>(2 * depth), ' '); }

    static void write(const JsonValue& value, int depth, std::string& out)
    {
        switch (value.kind())
        {
        case JsonValue::Kind::null: out += "null"; return;
        case JsonValue::Kind::boolean: out += value.as_bool() ? "true" : "false"; return;
        case JsonValue::Kind::number: write_number(value.as_number(), out); return;
        case JsonValue::Kind::text: write_text(value.as_text(), out); return;
        case JsonValue::Kind::array:
        case JsonValue::Kind::object: break;
        }
        const bool array = value.kind() == JsonValue::Kind::array;
        const std::size_t count = array ? value.items().size() : value.members().size();
        out += array ? '[' : '{';
        if (count == 0)
        {
            out += array ? ']' : '}';
            return;
        }
        const bool one_line = flat(value);
        for (std::size_t i = 0; i < count; ++i)
        {
            if (i > 0)
                out += one_line ? ", " : ",";
            if (!one_line)
            {
                out += '\n';
                indent(depth + 1, out);
            }
            if (array)
                write(value.items()[i], depth + 1, out);
            else
            {
                write_text(value.members()[i].first, out);
                out += ": ";
                write(value.members()[i].second, depth + 1, out);
            }
        }
        if (!one_line)
        {
            out += '\n';
            indent(depth, out);
        }
        out += array ? ']' : '}';
    }

    static void write_number(double number, std::string& out)
    {
        if (!std::isfinite(number))
            throw JsonError("a number that is not finite has no JSON form");
        char digits[32];
        const std::to_chars_result written = std::to_chars(digits, digits + sizeof digits, number);
        out.append(digits, written.ptr);
    }

    static void write_text(const std::string& text, std::string& out)
    {
        static constexpr char HEX[] = "0123456789abcdef";
        out += '"';
        for (const char c : text)
        {
            const auto byte = static_cast<unsigned char>(c);
            if (c == '"' || c == '\\')
            {
                out += '\\';
                out += c;
            }
            else if (c == '\n')
                out += "\\n";
            else if (c == '\t')
                out += "\\t";
            else if (c == '\r')
                out += "\\r";
            else if (byte < 0x20)
            {
                out += "\\u00";
                out += HEX[byte >> 4];
                out += HEX[byte & 0xF];
            }
            else
                out += c;
        }
        out += '"';
    }

    struct Reader
    {
        std::string_view text;
        std::size_t at = 0;

        [[noreturn]] void fail(const std::string& what) const
        {
            int line = 1;
            for (std::size_t i = 0; i < at && i < text.size(); ++i)
                line += text[i] == '\n' ? 1 : 0;
            throw JsonError("line " + std::to_string(line) + ": " + what);
        }

        void skip_space()
        {
            while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == '\n' || text[at] == '\r'))
                ++at;
        }

        bool take(char c)
        {
            skip_space();
            if (at < text.size() && text[at] == c)
            {
                ++at;
                return true;
            }
            return false;
        }

        void expect(char c)
        {
            if (!take(c))
                fail(std::string("'") + c + "' expected");
        }

        bool word(std::string_view w)
        {
            if (text.substr(at, w.size()) != w)
                return false;
            at += w.size();
            return true;
        }

        JsonValue value(int depth)
        {
            if (depth > MAX_DEPTH)
                fail("nested too deep");
            skip_space();
            if (at >= text.size())
                fail("a value expected, the text ends");
            const char c = text[at];
            if (c == '{')
                return object(depth);
            if (c == '[')
                return array(depth);
            if (c == '"')
                return JsonValue::of(string());
            if (word("true"))
                return JsonValue::of(true);
            if (word("false"))
                return JsonValue::of(false);
            if (word("null"))
                return {};
            return JsonValue::of(number());
        }

        JsonValue object(int depth)
        {
            ++at; // '{'
            JsonValue made = JsonValue::object();
            if (take('}'))
                return made;
            do
            {
                skip_space();
                if (at >= text.size() || text[at] != '"')
                    fail("a member's name expected");
                std::string key = string();
                expect(':');
                made.set(std::move(key), value(depth + 1));
            } while (take(','));
            expect('}');
            return made;
        }

        JsonValue array(int depth)
        {
            ++at; // '['
            JsonValue made = JsonValue::array();
            if (take(']'))
                return made;
            do
                made.push(value(depth + 1));
            while (take(','));
            expect(']');
            return made;
        }

        double number()
        {
            // RFC 8259's grammar: -? (0 | [1-9][0-9]*) (. [0-9]+)? ([eE] [+-]? [0-9]+)?
            const std::size_t start = at;
            const auto digit = [this] { return at < text.size() && text[at] >= '0' && text[at] <= '9'; };
            const auto digits = [&] {
                if (!digit())
                    fail("a digit expected");
                while (digit())
                    ++at;
            };
            if (at < text.size() && text[at] == '-')
                ++at;
            if (at < text.size() && text[at] == '0')
                ++at;
            else
                digits();
            if (at < text.size() && text[at] == '.')
            {
                ++at;
                digits();
            }
            if (at < text.size() && (text[at] == 'e' || text[at] == 'E'))
            {
                ++at;
                if (at < text.size() && (text[at] == '+' || text[at] == '-'))
                    ++at;
                digits();
            }
            double number = 0.0;
            const std::from_chars_result read = std::from_chars(text.data() + start, text.data() + at, number);
            if (read.ec != std::errc{} || !std::isfinite(number))
                fail("a number out of range");
            return number;
        }

        unsigned hex4()
        {
            if (at + 4 > text.size())
                fail("four hexadecimal digits expected");
            unsigned code = 0;
            for (int i = 0; i < 4; ++i, ++at)
            {
                const char c = text[at];
                code <<= 4;
                if (c >= '0' && c <= '9')
                    code |= static_cast<unsigned>(c - '0');
                else if (c >= 'a' && c <= 'f')
                    code |= static_cast<unsigned>(c - 'a' + 10);
                else if (c >= 'A' && c <= 'F')
                    code |= static_cast<unsigned>(c - 'A' + 10);
                else
                    fail("a hexadecimal digit expected");
            }
            return code;
        }

        static void utf8(std::uint32_t code, std::string& out)
        {
            if (code < 0x80)
                out += static_cast<char>(code);
            else if (code < 0x800)
            {
                out += static_cast<char>(0xC0 | (code >> 6));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
            else if (code < 0x10000)
            {
                out += static_cast<char>(0xE0 | (code >> 12));
                out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
            else
            {
                out += static_cast<char>(0xF0 | (code >> 18));
                out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
        }

        std::string string()
        {
            ++at; // '"'
            std::string out;
            while (true)
            {
                if (at >= text.size())
                    fail("a text not closed");
                const char c = text[at++];
                if (c == '"')
                    return out;
                if (static_cast<unsigned char>(c) < 0x20)
                    fail("a control character in a text");
                if (c != '\\')
                {
                    out += c;
                    continue;
                }
                if (at >= text.size())
                    fail("a text not closed");
                switch (text[at++])
                {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u':
                {
                    std::uint32_t code = hex4();
                    if (code >= 0xD800 && code < 0xDC00) // a high surrogate: its low one follows
                    {
                        if (!word("\\u"))
                            fail("a surrogate pair cut");
                        const std::uint32_t low = hex4();
                        if (low < 0xDC00 || low >= 0xE000)
                            fail("a surrogate pair cut");
                        code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                    }
                    else if (code >= 0xDC00 && code < 0xE000)
                        fail("a surrogate pair cut");
                    utf8(code, out);
                    break;
                }
                default: fail("an unknown escape");
                }
            }
        }
    };
};
} // namespace grms
