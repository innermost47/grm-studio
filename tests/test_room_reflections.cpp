// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A reflection is a path from its image source, through the KU100 of SADIE II: it arrives the image's distance over
// the speed of sound after the start, from the image's direction; each wall keeps sqrt(1 - alpha) of its pressure at
// every frequency; the source radiates it toward the wall it leaves for (its directivity, seen through the mirror); the
// direct sound designed as an image is the direct sound.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "constants/rooms.hpp"
#include "kit/fft.hpp"
#include "models/air_conditions.hpp"
#include "models/image_source.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/path_designer.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/listener/unfiltered.hpp"
#include "scene/room/image_sources.hpp"
#include "scene/room/room_absorption.hpp"
#include "scene/room/wall_reflection.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr std::size_t TRANSFORM = 8192;

// a directivity for the test: half the pressure behind the source
class HalfBehind final : public Directivity
{
public:
    double gain(double, const Vector3& direction) const override { return direction.x < 0.0 ? 0.5 : 1.0; }
};

std::vector<std::complex<double>> spectrum(std::span<const float> x)
{
    std::vector<std::complex<double>> s(TRANSFORM);
    for (std::size_t n = 0; n < x.size(); ++n)
        s[n] = x[n];
    Fft::transform(s, false);
    return s;
}

double distance(const Vector3& a, const Vector3& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

const ImageSource& image_behind(const std::vector<ImageSource>& images, RoomFace face)
{
    return *std::ranges::find_if(images, [&](const ImageSource& image) {
        int order = 0;
        for (const int hits : image.hits)
            order += hits;
        return order == 1 && image.hits[static_cast<std::size_t>(face)] == 1;
    });
}

// the largest |a[n] - ratio b[n]| over the largest |b[n]|
double mismatch(const std::vector<float>& a, const std::vector<float>& b, double ratio)
{
    double worst = 0.0, peak = 0.0;
    for (std::size_t n = 0; n < a.size(); ++n)
    {
        worst = std::max(worst, std::fabs(a[n] - ratio * b[n]));
        peak = std::max(peak, std::fabs(static_cast<double>(b[n])));
    }
    return worst / peak;
}
} // namespace

int main()
{
    test::TestReport report("room_reflections");
    const HrirSet head = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::ku100, RATE));
    const PathDesigner designer(head);
    const Omnidirectional omni;
    const Unfiltered nothing;
    const AirConditions air;

    ShoeboxRoom room;
    room.size = {7.0, 5.0, 3.0};
    room.faces.fill(SurfaceMaterialId::hard_surface);
    room.faces[static_cast<std::size_t>(RoomFace::floor)] = SurfaceMaterialId::carpet_tufted;
    const Pose source{{2.0, 2.5, 1.5}};
    const Pose listener{{5.0, 2.5, 1.5}};
    const std::vector<ImageSource> images = ImageSources::within(room, source.position, listener.position, 20.0);

    // the direct sound designed as an image is the direct sound, sample for sample
    const PathResponse direct = designer.design(source, omni, listener, air);
    const PathResponse as_image = designer.design(images.front(), source, omni, listener, air, nothing);
    report.expect(direct.delay == as_image.delay && direct.left == as_image.left && direct.right == as_image.right,
                  "the direct sound designed as an image is the direct sound");

    // the floor's reflection: later by its image's distance, from below
    const ImageSource& floor = image_behind(images, RoomFace::floor);
    const WallReflection carpet(room, floor);
    const PathResponse bounced = designer.design(floor, source, omni, listener, air, carpet);
    const double expected_delay = distance(floor.position, listener.position) / SoundSpeed::of(air) * RATE;
    report.expect(std::fabs(bounced.delay - expected_delay) < 1e-9,
                  "the floor's reflection arrives its image's distance over c after the start (" +
                      std::to_string(bounced.delay) + " samples)");

    // the carpet keeps sqrt(1 - alpha) of the pressure, band by band: against an unfiltered path from the same image,
    // weighted by 1 - alpha at each frequency (alpha varies within a band)
    const PathResponse bare = designer.design(floor, source, omni, listener, air, nothing);
    const auto with = spectrum(bounced.left), without = spectrum(bare.left);
    double worst = 0.0;
    for (const double centre : rooms::TABLE_BAND_CENTRES)
    {
        double heard = 0.0, expected = 0.0;
        for (std::size_t k = 1; k < TRANSFORM / 2; ++k)
        {
            const double f = static_cast<double>(k) * RATE / static_cast<double>(TRANSFORM);
            if (f < centre / std::sqrt(2.0) || f >= centre * std::sqrt(2.0))
                continue;
            const double energy = std::norm(without[k]);
            heard += std::norm(with[k]);
            expected += energy * (1.0 - RoomAbsorption::of_face(room, RoomFace::floor, f));
        }
        worst = std::max(worst, std::fabs(10.0 * std::log10(heard / expected)));
    }
    report.expect(worst < 0.05, "the carpet keeps 1 - alpha of the energy in every octave from 125 Hz to 8 kHz "
                                "(worst " + std::to_string(worst) + " dB)");

    // a source facing the front wall, half as loud behind: it sends the back wall's reflection backward (half), the
    // front wall's forward (whole)
    const HalfBehind half;
    const ImageSource& back = image_behind(images, RoomFace::back);
    const ImageSource& front = image_behind(images, RoomFace::front);
    const double back_mismatch = mismatch(designer.design(back, source, half, listener, air, nothing).left,
                                          designer.design(back, source, omni, listener, air, nothing).left, 0.5);
    const double front_mismatch = mismatch(designer.design(front, source, half, listener, air, nothing).left,
                                           designer.design(front, source, omni, listener, air, nothing).left, 1.0);
    report.expect(back_mismatch < 1e-6 && front_mismatch < 1e-6,
                  "the source sends the back wall's reflection from behind it, the front wall's from ahead");
    return report.finish();
}
