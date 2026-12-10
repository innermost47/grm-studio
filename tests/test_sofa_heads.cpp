// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The heads the build downloads (cmake/hrtf_sets.cmake) are those docs/hrtf-set.md chose, read as they are: SADIE II's
// KU100 and KEMAR at each published rate, under the Apache License of the University of York, measured at 8802
// directions 1.2 m away. Every measured direction is found again, any other one finds the measured direction nearest
// it, and each ear hears first and loudest the sound on its own side.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>

#include "constants/angles.hpp"
#include "constants/hrtf.hpp"
#include "kit/interaural_probe.hpp"
#include "kit/level_meter.hpp"
#include "models/listener_head.hpp"
#include "scene/geometry/spherical.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/hrir_grid.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr int OFF_GRID_DIRECTIONS = 500;

// the great-circle angle between two positions, by the haversine formula (not by the cosine the grid compares)
double angle_between(const SphericalPosition& a, const SphericalPosition& b)
{
    const double lat_a = a.elevation * angles::RADIANS_PER_DEGREE, lat_b = b.elevation * angles::RADIANS_PER_DEGREE;
    const double half_lat = 0.5 * (lat_b - lat_a);
    const double half_lon = 0.5 * (b.azimuth - a.azimuth) * angles::RADIANS_PER_DEGREE;
    const double h = std::sin(half_lat) * std::sin(half_lat) +
                     std::cos(lat_a) * std::cos(lat_b) * std::sin(half_lon) * std::sin(half_lon);
    return 2.0 * std::asin(std::sqrt(std::min(1.0, h)));
}

void check_file(test::TestReport& report, const HrirSet& set, ListenerHead head, std::size_t rate)
{
    const std::string name = std::string(hrtf::SADIE2_HEADS[static_cast<std::size_t>(head)]) + " at " +
                             std::to_string(static_cast<int>(hrtf::SADIE2_SAMPLE_RATES[rate])) + " Hz";
    report.expect(set.license.find(hrtf::SADIE2_COPYRIGHT) != std::string::npos &&
                      set.license.find(hrtf::SADIE2_LICENSE) != std::string::npos,
                  name + ": its License is the Apache License 2.0 of the University of York");
    report.expect(set.listener == hrtf::SADIE2_HEADS[static_cast<std::size_t>(head)] &&
                      set.description.find(head == ListenerHead::ku100 ? "KU100" : "KEMAR") != std::string::npos,
                  name + ": it is the head asked for");
    report.expect(set.sample_rate == hrtf::SADIE2_SAMPLE_RATES[rate] && set.length == hrtf::SADIE2_LENGTHS[rate],
                  name + ": its sample rate and its length");
    report.expect(set.positions.size() == hrtf::SADIE2_DIRECTIONS &&
                      set.left.size() == hrtf::SADIE2_DIRECTIONS * set.length && set.right.size() == set.left.size(),
                  name + ": 8802 directions, two ears");
    bool at_distance = true;
    for (const SphericalPosition& p : set.positions)
        at_distance = at_distance && std::fabs(p.distance - hrtf::SADIE2_DISTANCE) < 1e-6;
    report.expect(at_distance, name + ": every direction measured 1.2 m away");
    report.expect(LevelMeter::finite(set.left) && LevelMeter::finite(set.right), name + ": every tap is finite");
}

void check_grid(test::TestReport& report, const HrirSet& set)
{
    const HrirGrid grid(set);
    bool found_again = true;
    for (std::size_t i = 0; i < grid.size(); ++i)
    {
        const Vector3& wanted = grid.direction(i);
        const Vector3& found = grid.direction(grid.nearest(wanted));
        found_again = found_again && wanted.x * found.x + wanted.y * found.y + wanted.z * found.z > 1.0 - 1e-12;
    }
    report.expect(found_again, "every measured direction is found again");

    std::mt19937 random(2026);
    std::uniform_real_distribution<double> azimuth(0.0, 360.0), height(-1.0, 1.0);
    bool nearest = true;
    for (int k = 0; k < OFF_GRID_DIRECTIONS; ++k)
    {
        const SphericalPosition wanted{azimuth(random), std::asin(height(random)) / angles::RADIANS_PER_DEGREE, 1.0};
        const double found = angle_between(wanted, set.positions[grid.nearest(wanted)]);
        for (const SphericalPosition& p : set.positions)
            nearest = nearest && found <= angle_between(wanted, p) + 1e-9;
    }
    report.expect(nearest, "any direction finds the measured one nearest it (500 directions, the whole sphere)");
}

// a sound on one side reaches that ear first and loudest
void check_sides(test::TestReport& report, const HrirSet& set)
{
    const HrirGrid grid(set);
    for (const double azimuth : {90.0, 270.0})
    {
        const std::size_t p = grid.nearest(SphericalPosition{azimuth, 0.0, 1.0});
        const bool left_side = azimuth < 180.0;
        const long lag = InterauralProbe::lag(set.left_of(p), set.right_of(p), set.length - 1);
        const double louder_left = InterauralProbe::level_difference(set.left_of(p), set.right_of(p));
        const std::string side = left_side ? "left" : "right";
        report.expect(left_side ? louder_left > 0.0 : louder_left < 0.0,
                      "a sound on the " + side + " is loudest in the " + side + " ear");
        report.expect(left_side ? lag > 0 : lag < 0, "a sound on the " + side + " reaches the " + side + " ear first");
    }
}
} // namespace

int main()
{
    test::TestReport report("sofa_heads");
    const HeadFiles files(GRMS_SADIE2_DIR);
    for (const ListenerHead head : {ListenerHead::ku100, ListenerHead::kemar})
        for (std::size_t rate = 0; rate < hrtf::SADIE2_SAMPLE_RATES.size(); ++rate)
        {
            const auto file = files.at(head, hrtf::SADIE2_SAMPLE_RATES[rate]);
            if (!report.expect(file && std::filesystem::exists(*file), "the file of each head at each rate is there"))
                continue;
            const HrirSet set = SofaReader::load(*file);
            check_file(report, set, head, rate);
            if (rate == 1) // the grid is the same at every rate
            {
                check_grid(report, set);
                check_sides(report, set);
            }
        }

    report.expect(!files.at(ListenerHead::ku100, 88200.0).has_value(), "a rate the set was not published at has no file");
    bool refused = false;
    try
    {
        SofaReader::load(std::filesystem::path(GRMS_SADIE2_DIR) / "LICENSE.txt");
    }
    catch (const std::runtime_error&)
    {
        refused = true;
    }
    report.expect(refused, "a file that is not a SOFA set is refused");
    return report.finish();
}
