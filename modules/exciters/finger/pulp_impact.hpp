// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The finger's impact on a body, followed in time: the finger's mass lands on its pulp, which stiffens as it is pressed
// (an exponential pulp [D16], F = a (exp(b d) - 1)), stops it, then gives back the energy it did not dissipate [J03] as
// it lets go. Loading follows the pulp's law; unloading follows the same law n times as steep from the deepest point,
// F = (F_max + a) exp(n b (d - d_max)) - a, which gives back exactly 1 / n of the energy taken in: n = 1 / e^2, e the
// restitution of the strike network. The body is taken as still under the finger (a hand pan's 0.93 mm of steel has a
// point impedance of 85 N s/m, 8 sqrt(D rho h): it moves a few percent of the finger's speed).
//
// The force is mostly where the pulp is stiffest, near the deepest point: a peak on a soft start. Its shape changes
// with the finger's speed: a faster finger, a sharper peak, a brighter strike.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "constants/finger.hpp"
#include "models/finger_impact.hpp"
#include "models/finger_strike.hpp"

namespace grms
{
class PulpImpact
{
public:
    // the pulp's law: a in F = a (exp(b d) - 1), from its measured deflection at 2 N [D16] and its hardening b
    static double pulp_scale(double hardening)
    {
        return finger::PULP_REFERENCE_FORCE / std::expm1(hardening * finger::PULP_DEFLECTION_AT_REFERENCE_FORCE);
    }

    // the force of `strike` on the body over its contact
    static FingerImpact simulate(const FingerStrike& strike)
    {
        const double v0 = strike.velocity, e = strike.restitution.value, b = strike.pulp_hardening.value;
        if (!(v0 > 0.0 && e > 0.0 && e < 1.0 && b > 0.0))
            throw std::invalid_argument("an impact needs a speed, a restitution within (0, 1) and a hardening pulp");
        const double mass = strike.impulse.value / (v0 * (1.0 + e)); // J = m v (1 + e)
        const double a = pulp_scale(b), steepness = 1.0 / (e * e);

        // half a period of the stiffest the pulp gets: a time step far finer than the contact
        const double peak_guess = b * 0.5 * mass * v0 * v0 + a;
        const double dt =
            std::numbers::pi * std::sqrt(mass / (b * peak_guess)) / finger::IMPACT_STEPS_PER_HALF_PERIOD;
        double d = 0.0, v = v0, peak = 0.0, deepest = 0.0, t = 0.0;
        bool loading = true;
        const auto force = [&](double x) {
            if (loading)
                return a * std::expm1(b * std::max(0.0, x));
            return std::max(0.0, (peak + a) * std::exp(steepness * b * (x - deepest)) - a);
        };
        // the contact, sampled finely: the pulse is resampled on IMPACT_POINTS once its length is known
        std::vector<double> fine;
        fine.reserve(1 << 16);
        while (t < finger::IMPACT_MAX_SECONDS)
        {
            // classic Runge-Kutta on (d, v): m dv/dt = -F(d)
            const auto accel = [&](double x) { return -force(x) / mass; };
            const double k1d = v, k1v = accel(d);
            const double k2d = v + 0.5 * dt * k1v, k2v = accel(d + 0.5 * dt * k1d);
            const double k3d = v + 0.5 * dt * k2v, k3v = accel(d + 0.5 * dt * k2d);
            const double k4d = v + dt * k3v, k4v = accel(d + dt * k3d);
            const double next_v = v + dt / 6.0 * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
            d += dt / 6.0 * (k1d + 2.0 * k2d + 2.0 * k3d + k4d);
            if (loading && next_v <= 0.0)
            {
                loading = false; // the finger stops: the pulp lets go from here
                deepest = d;
                peak = a * std::expm1(b * d);
            }
            v = next_v;
            t += dt;
            const double f = force(d);
            if (!loading && f <= 0.0)
                break;
            fine.push_back(f);
        }
        if (fine.empty() || loading)
            throw std::runtime_error("the finger's impact did not end");

        constexpr auto points = static_cast<std::size_t>(finger::IMPACT_POINTS);
        FingerImpact impact;
        impact.duration = static_cast<double>(fine.size()) * dt;
        impact.peak_force = peak;
        for (std::size_t i = 0; i < points; ++i)
        {
            // the mean force over each of IMPACT_POINTS equal stretches: the impulse is kept whole
            const std::size_t from = fine.size() * i / points, to = fine.size() * (i + 1) / points;
            double sum = 0.0;
            for (std::size_t k = from; k < to; ++k)
                sum += fine[k];
            impact.force[i] =
                to > from ? sum / static_cast<double>(to - from) : (i > 0 ? impact.force[i - 1] : 0.0);
        }
        return impact;
    }

    // the impulse of a pulse (N s)
    static double impulse(const FingerImpact& impact)
    {
        double sum = 0.0;
        for (const double f : impact.force)
            sum += f;
        return sum * impact.duration / finger::IMPACT_POINTS;
    }

    // the force the pulse puts at `frequency`, over its impulse (1 at 0 Hz), its length scaled by `stretch`
    static double spectrum(const FingerImpact& impact, double frequency, double stretch = 1.0)
    {
        const double step = impact.duration * stretch / finger::IMPACT_POINTS;
        std::complex<double> sum = 0.0;
        double area = 0.0;
        for (int i = 0; i < finger::IMPACT_POINTS; ++i)
        {
            const double t = (i + 0.5) * step;
            const double f = impact.force[static_cast<std::size_t>(i)];
            sum += f * std::polar(1.0, -2.0 * std::numbers::pi * frequency * t);
            area += f;
        }
        return area > 0.0 ? std::abs(sum) / area : 0.0;
    }

    // the same, averaged in energy over the uncertainty of the contact's length (log-normal, `spread` its relative
    // uncertainty): the zeros of one exact pulse are not those of a strike whose length is known within a range
    static double expected_spectrum(const FingerImpact& impact, double frequency, double spread)
    {
        using finger::SPECTRUM_EXTENT;
        using finger::SPECTRUM_HALF_WIDTH;
        double energy = 0.0, weights = 0.0;
        for (int i = -SPECTRUM_HALF_WIDTH; i <= SPECTRUM_HALF_WIDTH; ++i)
        {
            const double z = SPECTRUM_EXTENT * i / SPECTRUM_HALF_WIDTH, w = std::exp(-0.5 * z * z);
            const double s = spectrum(impact, frequency, std::exp(z * spread));
            energy += w * s * s;
            weights += w;
        }
        return std::sqrt(energy / weights);
    }
};
} // namespace grms
