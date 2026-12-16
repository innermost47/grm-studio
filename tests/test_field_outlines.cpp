// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The tone fields as they lie on the shell (instruments/handpan/field_outlines.hpp), D Kurd: each as large as its
// resolved plate scaled as the measured outlines are to theirs (the scale solved by the build = solved here), its
// axes in the measured ratio [Dz], its dimple inside the patent's range [US19]; each on the shell, facing out of it, a ring field's long axis away from the ding, the ding's to the player's right; a touch point goes
// to the shell and back; no two fields overlap, none reaches past the rim.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

#include "constants/handpan/body.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/field_outlines.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/outline_scale.hpp"
#include "instruments/handpan/shell_meridian.hpp"
#include "kit/vector_math.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr double RATE = 48000.0;
constexpr double EXACT = 1e-9;
constexpr int OUTLINE_POINTS = 64;

double on_shell(const Vector3& p)
{
    const double rim = DING_SHELL_DIAMETER / 2.0, top = HANG_HEIGHT / 2.0;
    return (p.x * p.x + p.y * p.y) / (rim * rim) + p.z * p.z / (top * top);
}

// where a shell point falls in a field's ellipse: below 1 inside
double inside(const FieldOutline& field, const Vector3& point)
{
    const TouchPoint t = FieldOutlines::touch_of(field, point);
    return t.x * t.x + t.y * t.y;
}
} // namespace

int main()
{
    test::TestReport report("field_outlines");
    Settings settings;
    settings.notes.assign(D_KURD.begin(), D_KURD.end());
    const HandpanModel model = HandpanInstrument::solve(settings, RATE);
    const SoundModel& sound = model.sound();
    const std::vector<FieldOutline> fields = FieldOutlines::of(sound);
    report.expect(static_cast<int>(fields.size()) == sound.field_count, "one outline per field");

    const Measured scale = OutlineScale::solve();
    std::printf("outline scale %.4f, spread %.4f\n", scale.value, scale.spread);
    report.expect(scale == solved::OUTLINE_SCALE, "the outline scale solved by the build = solved here, bit for bit");
    report.expect(scale.value > 0.8 && scale.value < 1.0 && scale.spread < 0.05,
                  "the measured outlines a little smaller than their plates, all alike");
    report.expect_near(RING_FIELD_AXIS_RATIO, 0.71989, 0.0001, "the ring fields' axes, the mean of the measured ones");
    for (std::size_t f = 0; f < fields.size(); ++f)
    {
        const FieldOutline& o = fields[f];
        const std::string name = "field " + std::to_string(f);
        std::printf("%s: note %d, axes %.1f x %.1f mm, dimple %.1f x %.1f mm\n", name.c_str(), o.note,
                    2e3 * o.semi_major, 2e3 * o.semi_minor, 2e3 * o.dimple_semi_major, 2e3 * o.dimple_semi_minor);
        report.expect(o.note == sound.fields[f].note, name + ": its note");
        report.expect_near(std::numbers::pi * o.semi_major * o.semi_minor,
                           sound.fields[f].area * solved::OUTLINE_SCALE.value * solved::OUTLINE_SCALE.value, EXACT,
                           name + ": as large as its plate, scaled as the measured outlines");
        report.expect_near(o.semi_minor / o.semi_major, f == 0 ? DING_AXIS_RATIO : RING_FIELD_AXIS_RATIO, EXACT,
                           name + ": its axes in the measured ratio");
        const double dimple = 2.0 * std::sqrt(o.dimple_semi_major * o.dimple_semi_minor);
        report.expect(dimple >= DIMPLE_DIAMETER_MIN && dimple <= DIMPLE_DIAMETER_MAX,
                      name + ": its dimple 1 to 2 inches across");
        report.expect(std::fabs(on_shell(o.centre) - 1.0) < EXACT, name + ": its centre on the shell");
        report.expect(std::fabs(VectorMath::length(o.normal) - 1.0) < EXACT &&
                          VectorMath::dot(o.normal, o.centre) > 0.0,
                      name + ": facing out of the shell");
        bool round_trip = true, on = true;
        for (const TouchPoint t : {TouchPoint{0.5, 0.0}, TouchPoint{-0.3, 0.6}, TouchPoint{0.7, -0.7}})
        {
            const Vector3 p = FieldOutlines::touched(o, t);
            const TouchPoint back = FieldOutlines::touch_of(o, p);
            round_trip = round_trip && std::fabs(back.x - t.x) < 1e-6 && std::fabs(back.y - t.y) < 1e-6;
            on = on && std::fabs(on_shell(p) - 1.0) < EXACT;
        }
        report.expect(on, name + ": its touch points on the shell");
        report.expect(round_trip, name + ": a touch point to the shell and back");
        if (f > 0)
            report.expect(ShellMeridian::way_of(FieldOutlines::touched(o, {1.0, 0.0})) > o.way,
                          name + ": its long axis away from the ding");
        report.expect(o.way + (f > 0 ? o.semi_major : 0.0) <= ShellMeridian::length() + EXACT,
                      name + ": inside the rim");
    }
    const Vector3 right = FieldOutlines::touched(fields[0], {1.0, 0.0});
    report.expect(right.y < 0.0 && std::fabs(right.x) < EXACT, "the ding's long axis to the player's right");

    int overlaps = 0;
    for (std::size_t i = 0; i < fields.size(); ++i)
        for (std::size_t j = 0; j < fields.size(); ++j)
            if (i != j)
                for (int k = 0; k < OUTLINE_POINTS; ++k)
                {
                    const double a = 2.0 * std::numbers::pi * k / OUTLINE_POINTS;
                    const Vector3 p = FieldOutlines::on_shell(fields[i], fields[i].semi_major * std::cos(a),
                                                              fields[i].semi_minor * std::sin(a));
                    if (inside(fields[j], p) < 1.0)
                    {
                        ++overlaps;
                        std::printf("field %zu reaches into field %zu\n", i, j);
                        break;
                    }
                }
    report.expect(overlaps == 0, "no two fields overlap");
    return report.finish();
}
