// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's lips, the valve of a brass or a didgeridoo [F06] Eq. (9), as an outward swinging door (+, -): the mouth's
// pressure opens it, the bore's closes it (models/lip_settings.hpp). Its opening y = S - S0 follows a damped
// oscillator, stepped exactly over each sample (the matrix exponential of its two states, the pressure held). The area
// it lets air through is S, or nothing while it is pressed shut: the lips pass through each other, the "transparent
// closure" of [F06] III. Settings changed while it sounds (the lips tightened) keep its state.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>

#include "models/lip_settings.hpp"

namespace grms
{
class LipValve
{
public:
    void prepare(const LipSettings& settings, double sample_rate)
    {
        using Complex = std::complex<double>;
        rest_ = settings.rest_area;
        const double w0 = 2.0 * std::numbers::pi * settings.natural_frequency, damping = w0 / settings.quality;
        // A = [[0, 1], [-w0^2, -damping]], its eigenvalues l1, l2; e^{AT} = c0 I + c1 A (Sylvester)
        const Complex root = std::sqrt(Complex{damping * damping / 4.0 - w0 * w0, 0.0});
        Complex l1 = -damping / 2.0 + root, l2 = -damping / 2.0 - root;
        if (std::abs(l1 - l2) < DISTINCT * w0) // critically damped: the eigenvalues parted a little
        {
            l1 += DISTINCT * w0;
            l2 -= DISTINCT * w0;
        }
        const double t = 1.0 / sample_rate;
        const Complex e1 = std::exp(l1 * t), e2 = std::exp(l2 * t);
        const double c0 = ((l1 * e2 - l2 * e1) / (l1 - l2)).real(), c1 = ((e1 - e2) / (l1 - l2)).real();
        a_ = {c0, c1, -w0 * w0 * c1, c0 - damping * c1};
        // the pressure held over the sample: A^-1 (e^{AT} - I) [0, K]
        const double m01 = a_[1], m11 = a_[3] - 1.0;
        const double k = settings.gain, determinant = w0 * w0;
        // A^-1 = [[-damping, -1], [w0^2, 0]] / w0^2
        b_ = {(-damping * m01 - m11) * k / determinant, (w0 * w0 * m01) * k / determinant};
    }

    // advances one sample under this pressure difference across the lips, mouth minus bore (Pa)
    void step(double pressure)
    {
        const double y = a_[0] * y_ + a_[1] * v_ + b_[0] * pressure;
        v_ = a_[2] * y_ + a_[3] * v_ + b_[1] * pressure;
        y_ = y;
    }

    // the area the air goes through (m2)
    double area() const { return std::max(rest_ + y_, 0.0); }

    // the opening, negative while the lips are pressed together (m2)
    double opening() const { return rest_ + y_; }

    void silence()
    {
        y_ = 0.0;
        v_ = 0.0;
    }

private:
    static constexpr double DISTINCT = 1e-6;
    std::array<double, 4> a_{1.0, 0.0, 0.0, 1.0};
    std::array<double, 2> b_{};
    double rest_ = 0.0;
    double y_ = 0.0, v_ = 0.0;
};
} // namespace grms
