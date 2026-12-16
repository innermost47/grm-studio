// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// JSON written and read back (kit/json_text.hpp): every kind of value the same after the round trip, numbers to the
// last bit (the shortest form that reads back, std::to_chars), texts escaped and \u read to UTF-8, a container of
// scalars on one line, a malformed text refused at its line, a value nested too deep refused, a number that is not
// finite never written.
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "kit/json_error.hpp"
#include "kit/json_text.hpp"
#include "kit/json_value.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// the error JsonText::parse gives `text`, or "" when it reads it
std::string refusal(const std::string& text)
{
    try
    {
        JsonText::parse(text);
    }
    catch (const JsonError& e)
    {
        return e.what();
    }
    return "";
}
} // namespace

int main()
{
    test::TestReport report("json_text");

    JsonValue value = JsonValue::object()
                          .set("name", JsonValue::of(std::string("Verse")))
                          .set("loop", JsonValue::of(true))
                          .set("nothing", JsonValue{})
                          .set("place", JsonValue::array().push(JsonValue::of(1.5)).push(JsonValue::of(-2.0)))
                          .set("cards", JsonValue::array()
                                            .push(JsonValue::object().set("bars", JsonValue::of(4.0)))
                                            .push(JsonValue::object()));
    const std::string written = JsonText::write(value);
    report.expect(JsonText::parse(written) == value && JsonText::write(JsonText::parse(written)) == written,
                  "every kind of value the same after the round trip, written the same again");
    report.expect(written == "{\n"
                             "  \"name\": \"Verse\",\n"
                             "  \"loop\": true,\n"
                             "  \"nothing\": null,\n"
                             "  \"place\": [1.5, -2],\n"
                             "  \"cards\": [\n"
                             "    {\"bars\": 4},\n"
                             "    {}\n"
                             "  ]\n"
                             "}\n",
                  "written for people: two spaces a level, a container of scalars on one line, members in order");

    const std::vector<double> numbers{0.1, 1.0 / 3.0, 1e-300, std::numeric_limits<double>::denorm_min(),
                                      std::numeric_limits<double>::max(), -273.15, 4294967295.0, 0.0};
    bool exact = true;
    for (const double number : numbers)
    {
        const double read = JsonText::parse(JsonText::write(JsonValue::of(number))).as_number();
        exact = exact && std::bit_cast<std::uint64_t>(read) == std::bit_cast<std::uint64_t>(number);
    }
    report.expect(exact, "numbers read back to the last bit (0.1, 1/3, 1e-300, the smallest, the largest...)");

    const std::string awkward = "a \"quote\", a \\, a\nline, a\ttab, \x01, \xC3\xA9 \xE2\x99\xAD";
    report.expect(JsonText::parse(JsonText::write(JsonValue::of(awkward))).as_text() == awkward &&
                      JsonText::write(JsonValue::of(std::string("\x01"))) == "\"\\u0001\"\n",
                  "texts escaped and read back, control characters as \\u, UTF-8 left as it is");
    report.expect(JsonText::parse("\"\\u00e9\\ud834\\udd1e\\/\"").as_text() == "\xC3\xA9\xF0\x9D\x84\x9E/",
                  "\\u read to UTF-8, a surrogate pair to one character");

    report.expect(refusal("{\n  \"a\": 1,\n}").starts_with("line 3:") && refusal("[1 2]") != "" &&
                      refusal("tru") != "" && refusal("\"open") != "" && refusal("01") != "" &&
                      refusal("1.") != "" && refusal("-") != "" && refusal("\"\\ud834\"") != "" &&
                      refusal("[1] 2") != "" && refusal("1e999") != "" && refusal("") != "",
                  "malformed texts refused, at their line");
    report.expect(refusal(std::string(JsonText::MAX_DEPTH + 2, '[') + std::string(JsonText::MAX_DEPTH + 2, ']')) != "" &&
                      refusal(std::string(JsonText::MAX_DEPTH, '[') + std::string(JsonText::MAX_DEPTH, ']')) == "",
                  "nested too deep refused, before the stack is");

    bool refused = false;
    try
    {
        JsonText::write(JsonValue::of(std::nan("")));
    }
    catch (const JsonError&)
    {
        refused = true;
    }
    report.expect(refused, "a number that is not finite never written");

    bool wrong_kind = false;
    try
    {
        JsonValue::of(1.0).as_text();
    }
    catch (const JsonError& e)
    {
        wrong_kind = std::string(e.what()) == "a text expected, a number found";
    }
    report.expect(wrong_kind, "a value read as another kind says what it is");
    return report.finish();
}
