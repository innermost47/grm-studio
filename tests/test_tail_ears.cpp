// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a head makes of a diffuse field (scene/listener/diffuse_field.hpp) and the tail's ear filters drawn from it
// (scene/listener/tail_ears_design.hpp). On SADIE II's own grid, uneven in elevation, responses made up to known gains
// average as the sphere does: a gain z (the direction's height) gives a power of 1/3, the mean of z^2 over the sphere,
// and a coherence of 0 against a gain 1, the mean of z being 0. Of the real heads, KU100 and KEMAR: the coherence lies
// in [0, 1], the ears hear the same at the lowest bin, the wavelength dwarfing the head (the next bin, 187.5 Hz with
// SADIE II's 256 taps at 48 kHz, is already 0.81: two points a head apart decorrelate fast in a diffuse field), and
// both ears receive the same power, the heads being symmetric. The four filters, at every bin of their transform: left
// = first_left r1 + second_left r2 and right = first_right r1 + second_right r2 give P_L, P_R and Phi exactly ([MF09]
// eq. (2)-(4)), with the same linear phase, the latency, whether r1, r2 are uncorrelated and of equal power or not
// (their covariance undone, at the scale of their mean power).
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

#include "kit/fft.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/tail_ears.hpp"
#include "models/tail_levels.hpp"
#include "scene/geometry/spherical.hpp"
#include "scene/listener/diffuse_field.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/hrir_grid.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/listener/tail_ears_design.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr double SPHERE_MEAN_OF_SQUARE = 1.0 / 3.0;
constexpr double GAIN_TOLERANCE = 0.01;    // relative, the grid's nearest directions standing for the sphere
constexpr double LOW_COHERENCE = 0.95;
constexpr double SYMMETRY_DB = 1.0;        // band means, 200 Hz ... 16 kHz
constexpr double SYMMETRY_FROM = 200.0;    // Hz
constexpr double SYMMETRY_TO = 16000.0;    // Hz
constexpr double EXACT = 1e-4;             // relative: float filters
constexpr double PHASE_TOLERANCE = 1e-3;   // rad

// a head whose every response is a unit impulse at the first tap, times the gain each ear has from its direction
template <typename LeftGain, typename RightGain>
HrirSet made_up_head(const HrirSet& grid_of, LeftGain left_gain, RightGain right_gain)
{
    HrirSet set;
    set.sample_rate = grid_of.sample_rate;
    set.length = grid_of.length;
    set.positions = grid_of.positions;
    set.left.assign(set.positions.size() * set.length, 0.0f);
    set.right.assign(set.left.size(), 0.0f);
    for (std::size_t i = 0; i < set.positions.size(); ++i)
    {
        const Vector3 d = spherical::direction_of(set.positions[i]);
        set.left[i * set.length] = static_cast<float>(left_gain(d));
        set.right[i * set.length] = static_cast<float>(right_gain(d));
    }
    return set;
}

void check_weighting(test::TestReport& report, const HrirSet& head)
{
    const HrirGrid grid(head);
    const auto height = [](const Vector3& d) { return d.z; };
    const auto one = [](const Vector3&) { return 1.0; };
    const HrirSet set = made_up_head(head, height, one);
    const DiffuseField field(set, grid);
    double simple = 0.0;
    for (const SphericalPosition& p : set.positions)
    {
        const double z = spherical::direction_of(p).z;
        simple += z * z / static_cast<double>(set.positions.size());
    }
    report.expect_near(field.left_power(1), SPHERE_MEAN_OF_SQUARE, GAIN_TOLERANCE,
                       "a gain z over SADIE II's grid: power 1/3, the sphere's mean of z^2 (the grid's plain mean "
                       "gives " + std::to_string(simple) + ")");
    report.expect_near(field.right_power(1), 1.0, GAIN_TOLERANCE, "a gain 1: power 1");
    report.expect(field.coherence(1) < GAIN_TOLERANCE, "a gain z against a gain 1: coherence 0, the mean of z");
}

void check_head(test::TestReport& report, const HrirSet& head, const std::string& name)
{
    const DiffuseField field(head, HrirGrid(head));
    const std::size_t bins = field.size() / 2 + 1;
    bool bounded = true;
    for (std::size_t k = 0; k < bins; ++k)
        bounded = bounded && field.coherence(k) >= 0.0 && field.coherence(k) <= 1.0;
    report.expect(bounded, name + ": the coherence lies in [0, 1] at every bin");
    report.expect(field.coherence(0) >= LOW_COHERENCE, name + ": the ears hear the same diffuse field at the lowest "
                                                              "bin (coherence " + std::to_string(field.coherence(0)) +
                                                              ", at least 0.95)");
    double worst = 0.0;
    for (double from = SYMMETRY_FROM; from < SYMMETRY_TO; from *= 2.0)
    {
        double left = 0.0, right = 0.0;
        for (std::size_t k = 0; k < bins; ++k)
            if (field.frequency(k) >= from && field.frequency(k) < 2.0 * from)
            {
                left += field.left_power(k);
                right += field.right_power(k);
            }
        worst = std::max(worst, std::fabs(10.0 * std::log10(left / right)));
    }
    report.expect(worst <= SYMMETRY_DB, name + ": both ears receive the same power by octave, within 1 dB (worst " +
                                            std::to_string(worst) + " dB)");
}

std::vector<std::complex<double>> spectrum_of(const std::vector<float>& response)
{
    std::vector<std::complex<double>> s(response.begin(), response.end());
    Fft::transform(s, false);
    return s;
}

// a network whose outputs have these powers and this covariance in every octave
TailLevels network_of(double first, double second, double cross)
{
    TailLevels levels;
    levels.first.fill(first);
    levels.second.fill(second);
    levels.cross.fill(cross);
    return levels;
}

void check_ears(test::TestReport& report, const HrirSet& head, const TailLevels& levels, const std::string& name)
{
    const DiffuseField field(head, HrirGrid(head));
    const TailEars ears = TailEarsDesign::design(field, levels);
    // the outputs' covariance over their mean power
    const double mean = levels.mean(0);
    const double s11 = levels.first[0] / mean, s22 = levels.second[0] / mean, s12 = levels.cross[0] / mean;
    const auto a = spectrum_of(ears.first_left), b = spectrum_of(ears.second_left);
    const auto c = spectrum_of(ears.first_right), d = spectrum_of(ears.second_right);
    const std::size_t size = field.size();
    bool powers = true, coherence = true, phase = true;
    for (std::size_t k = 0; k <= size / 2; ++k)
    {
        // the power of x r1 + y r2
        const auto power = [&](std::complex<double> x, std::complex<double> y) {
            return std::norm(x) * s11 + std::norm(y) * s22 + 2.0 * (x * std::conj(y)).real() * s12;
        };
        const double left = power(a[k], b[k]), right = power(c[k], d[k]);
        powers = powers && std::fabs(left - field.left_power(k)) <= EXACT * field.left_power(k) &&
                 std::fabs(right - field.right_power(k)) <= EXACT * field.right_power(k);
        const std::complex<double> cross = a[k] * std::conj(c[k]) * s11 + b[k] * std::conj(d[k]) * s22 +
                                           (a[k] * std::conj(d[k]) + b[k] * std::conj(c[k])) * s12;
        const double phi = std::abs(cross) / std::sqrt(left * right);
        coherence = coherence && std::fabs(phi - field.coherence(k)) <= EXACT;
        // the latency's phase, -2 pi k latency / size, up to the sign of a real magnitude
        const double expected =
            -2.0 * std::numbers::pi * static_cast<double>(k) * ears.latency / static_cast<double>(size);
        for (const auto* s : {&a, &b, &c, &d})
        {
            if (std::abs((*s)[k]) < EXACT * std::sqrt(field.left_power(k) + field.right_power(k)))
                continue;
            const double off = std::remainder(std::arg((*s)[k]) - expected, std::numbers::pi);
            phase = phase && std::fabs(off) <= PHASE_TOLERANCE;
        }
    }
    report.expect(ears.first_left.size() == size && ears.latency == static_cast<double>(size / 2),
                  name + ": four filters as long as the head's transform, half of it late");
    report.expect(powers, name + ": at every bin, each ear's power is P of the diffuse field");
    report.expect(coherence, name + ": at every bin, the ears' coherence is Phi of the diffuse field");
    report.expect(phase, name + ": the four filters share one linear phase, the latency");
}
} // namespace

int main()
{
    test::TestReport report("tail_ears");
    const HeadFiles files(GRMS_SADIE2_DIR);
    const HrirSet ku100 = SofaReader::load(*files.at(ListenerHead::ku100, RATE));
    const HrirSet kemar = SofaReader::load(*files.at(ListenerHead::kemar, RATE));
    check_weighting(report, ku100);
    check_head(report, ku100, "KU100");
    check_head(report, kemar, "KEMAR");
    check_ears(report, ku100, network_of(1.0, 1.0, 0.0), "KU100, outputs uncorrelated");
    check_ears(report, kemar, network_of(1.0, 1.0, 0.0), "KEMAR, outputs uncorrelated");
    check_ears(report, ku100, network_of(1.0, 3.0, 0.9 * std::sqrt(3.0)), "KU100, outputs correlated (0.9), unequal");
    check_ears(report, kemar, network_of(1.0, 3.0, 0.9 * std::sqrt(3.0)), "KEMAR, outputs correlated (0.9), unequal");
    return report.finish();
}
