// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel's profiles, common to every instrument: a profile writes all its recipes on a span or nothing (one refused,
// or made for another kind of instrument); written to JSON and read back the same to the last bit, saved over the last
// file with nothing left beside it; a file of another format, of a newer form, with a lane, a shape or a value the
// instrument does not have, or made for another instrument, refused saying where. The didgeridoo's: many, each named
// once, each written on a bar of a blank part that still fits; its dingo howl played as a howl.
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "constants/didgeridoo/calls.hpp"
#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_profiles.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "modules/feel/common_shapes.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/feel_profiles.hpp"
#include "modules/feel/profile_file.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::feel;

namespace
{
constexpr std::size_t K = KNOTS_PER_BEAT;

class TestInstrument final : public FeelInstrument
{
public:
    std::string_view kind() const override { return "test"; }
    std::span<const LaneSpec> lanes() const override { return specs_; }
    std::span<const LaneShape> shapes(std::size_t) const override { return CommonShapes::all(); }

private:
    std::vector<LaneSpec> specs_{{"A", 0.0, 1.0, 0.0, LaneMotion::smooth},
                                 {"B", -1.0, 1.0, 0.0, LaneMotion::smooth}};
};

const TestInstrument INSTRUMENT;

LaneRecipe recipe(std::size_t lane, const char* shape, std::optional<std::size_t> source = {})
{
    LaneRecipe r;
    r.lane = lane;
    r.shape = shape;
    r.source = source;
    return r;
}

// a profile with every member of a recipe away from its default value
FeelProfile a_profile()
{
    LaneRecipe drift = recipe(0, "Drift");
    drift.start = 0.1;
    drift.end = 0.9;
    drift.bend = -0.3;
    drift.variation = 0.25;
    drift.smooth = 0.8;
    drift.amount = 0.6;
    drift.phase = 1.0 / 3.0;
    drift.seed = 9007199254740991ULL;
    drift.mode = RecipeMode::add;
    LaneRecipe follower = recipe(1, "Wave", 0);
    follower.link = -0.45;
    return {"Wandering \xC3\xA9", "test", {drift, follower}};
}

// the error ProfileFile::read gives `text`, or "" when it reads it
std::string refusal(const std::string& text, const FeelInstrument& instrument = INSTRUMENT)
{
    try
    {
        ProfileFile::read(text, instrument);
    }
    catch (const std::exception& e)
    {
        return e.what();
    }
    return "";
}

std::string replaced(std::string text, const std::string& from, const std::string& to)
{
    const std::size_t at = text.find(from);
    return at == std::string::npos ? "" : text.replace(at, from.size(), to);
}

void check_applied(test::TestReport& report)
{
    const FeelLanes blank = FeelPart::blank(INSTRUMENT.lanes(), 4.0);
    FeelLanes lanes = blank;
    report.expect(FeelProfiles::apply(lanes, INSTRUMENT, {}, a_profile(), K, 2 * K) && lanes.zones.size() == 2 &&
                      lanes.knots[0][0] == blank.knots[0][0] && lanes.knots[1][K + 5] != 0.0,
                  "a profile writes each of its recipes on its span");
    FeelProfile refused = a_profile();
    refused.recipes.push_back(recipe(0, "Flat", 1)); // A following B following A, over the same knots
    FeelLanes untouched = blank;
    report.expect(!FeelProfiles::apply(untouched, INSTRUMENT, {}, refused, K, 2 * K) && untouched == blank,
                  "one recipe refused: nothing written");
    FeelProfile other = a_profile();
    other.instrument = "didgeridoo";
    report.expect(!FeelProfiles::apply(untouched, INSTRUMENT, {}, other, K, 2 * K) && untouched == blank,
                  "made for another kind of instrument: nothing written");
}

void check_files(test::TestReport& report)
{
    const FeelProfile profile = a_profile();
    const std::string written = ProfileFile::write(profile, INSTRUMENT);
    report.expect(ProfileFile::read(written, INSTRUMENT) == profile &&
                      ProfileFile::write(ProfileFile::read(written, INSTRUMENT), INSTRUMENT) == written,
                  "the profile read back the same, to the last bit, and written the same again");
    report.expect(written.starts_with("{\n  \"format\": \"GRM Studio Feel profile\",\n  \"version\": 1,\n") &&
                      written.find("\"lane\": \"A\"") != std::string::npos &&
                      written.find("\"follows\": \"A\"") != std::string::npos,
                  "the file says what it is, and names its lanes");

    report.expect(refusal(replaced(written, "GRM Studio Feel profile", "GRM Studio project"))
                          .starts_with("not a GRM Studio Feel profile") &&
                      refusal(replaced(written, "\"version\": 1", "\"version\": 2")).find("newer") != std::string::npos,
                  "another format, a newer form refused (" +
                      refusal(replaced(written, "\"version\": 1", "\"version\": 2")) + ")");
    const std::string no_lane = refusal(replaced(written, "\"lane\": \"A\"", "\"lane\": \"Z\""));
    const std::string no_shape = refusal(replaced(written, "\"Wave\"", "\"Wah\""));
    const std::string too_far = refusal(replaced(written, "\"link\": -0.45", "\"link\": -1.5"));
    const std::string itself = refusal(replaced(written, "\"follows\": \"A\"", "\"follows\": \"B\""));
    report.expect(no_lane.starts_with("recipes[0].lane: ") &&
                      no_shape.starts_with("recipes[1].shape: ") && too_far.starts_with("recipes[1].link: ") &&
                      itself.starts_with("recipes[1].follows: "),
                  "a lane, a shape, a value the instrument does not have refused, saying where (" + no_lane + "; " +
                      no_shape + "; " + too_far + "; " + itself + ")");
    const didgeridoo::DidgeridooFeel didgeridoo;
    const std::string other = refusal(written, didgeridoo);
    report.expect(other.starts_with("instrument: "), "made for another instrument refused (" + other + ")");

    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "grms_test_feel_profiles";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    const std::filesystem::path file = folder / (std::u8string(u8"Drift é") + u8".grmfeel");
    ProfileFile::save(file, profile, INSTRUMENT);
    FeelProfile changed = profile;
    changed.recipes.pop_back();
    ProfileFile::save(file, changed, INSTRUMENT); // over the last one
    std::size_t files = 0;
    for ([[maybe_unused]] const auto& entry : std::filesystem::directory_iterator(folder))
        ++files;
    report.expect(ProfileFile::load(file, INSTRUMENT) == changed && files == 1,
                  "saved over the last file, opened the same, nothing left beside it");
    std::filesystem::remove_all(folder);
}

void check_didgeridoo(test::TestReport& report)
{
    using namespace grms::didgeridoo;
    const DidgeridooFeel didgeridoo;
    const std::vector<FeelProfile>& profiles = DidgeridooProfiles::all();
    std::set<std::string> names;
    bool all_written = true, all_read = true;
    for (const FeelProfile& profile : profiles)
    {
        names.insert(profile.name);
        DidgeridooPart part = DidgeridooLanes::blank("Profiles", {}, 2);
        const bool written = FeelProfiles::apply(part.lanes, didgeridoo, part.signature, profile, 4 * K, 4 * K) &&
                             DidgeridooLanes::fits(part);
        all_written = all_written && written;
        all_read = all_read &&
                   ProfileFile::read(ProfileFile::write(profile, didgeridoo), didgeridoo) == profile;
        if (!written)
            report.expect(false, "\"" + profile.name + "\" written on a bar");
    }
    report.expect(profiles.size() >= 18 && names.size() == profiles.size() &&
                      DidgeridooProfiles::named("Growl") != nullptr && DidgeridooProfiles::named("Growls") == nullptr,
                  "the didgeridoo's profiles: many (" + std::to_string(profiles.size()) + "), each named once");
    report.expect(all_written, "each written on a bar of a blank part, which still fits");
    report.expect(all_read, "each written to a file and read back the same");

    // the dingo howl over the second bar, played at the drone a player usually plays
    DidgeridooPart part = DidgeridooLanes::blank("Howl", {}, 2);
    FeelProfiles::apply(part.lanes, didgeridoo, part.signature, *DidgeridooProfiles::named("Dingo howl"), 4 * K, 4 * K);
    const PartPerformance performance(part, {1000.0, USUAL_DRONE, 1.6});
    const double seconds_per_beat = 0.5;
    double highest = 0.0, last = 0.0;
    for (int step = 0; step <= 64; ++step)
    {
        const Playing p = performance.at(4.0 + 4.0 * step / 64.0, seconds_per_beat);
        highest = std::max(highest, p.voice);
        if (step == 62)
            last = p.voice;
    }
    const Playing before = performance.at(2.0, seconds_per_beat);
    report.expect(before.voice == 0.0 && std::fabs(highest - HOWL_HIGH) < 0.02 * HOWL_HIGH &&
                      last > HOWL_LOW && last < 0.6 * HOWL_HIGH,
                  "the dingo howl played: silent before, up to " + std::to_string(highest) + " Hz, settling to " +
                      std::to_string(last) + " Hz");
    report.expect(performance.at(5.5, seconds_per_beat).pressure > performance.at(2.0, seconds_per_beat).pressure,
                  "the breath swelling with it");
}
} // namespace

int main()
{
    test::TestReport report("feel_profiles");
    check_applied(report);
    check_files(report);
    check_didgeridoo(report);
    return report.finish();
}
