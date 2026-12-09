// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Accurate cascade graphic equalizer ([VR19], constants/room_tail.hpp): one modified Orfanidis band filter per octave
// and a first-order high shelf [PVS19], their gains fitted by least squares over the sections' responses at a dense
// grid of design points, then refined by Gauss-Newton steps on the actual responses. On the solver thread only. Ported
// from GRM Monolith.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <utility>

#include "constants/room_tail.hpp"
#include "models/biquad_coefficients.hpp"

namespace grms
{
class GraphicEqualizerDesign
{
public:
    static constexpr std::size_t POINTS = room_tail::DESIGN_POINTS;
    using BandGains = std::array<double, room_tail::BANDS>;
    using DesignGains = std::array<double, POINTS>;
    using Sections = std::array<BiquadCoefficients, room_tail::EQ_SECTIONS>; // the bands, then the shelf

    // log-spaced from a little below the lowest band centre to a little beyond the highest; every centre is a point
    static double frequency(std::size_t point)
    {
        return room_tail::BAND_CENTRES[0] *
               std::exp2((static_cast<double>(point) - static_cast<double>(room_tail::POINTS_BELOW_BOTTOM)) /
                         static_cast<double>(room_tail::POINTS_PER_OCTAVE));
    }
    static constexpr std::size_t band_point(std::size_t band)
    {
        return room_tail::POINTS_BELOW_BOTTOM + band * room_tail::POINTS_PER_OCTAVE;
    }

    // sections following `target` (dB) at the band centres, interpolated in log frequency between them, held beyond
    // the lowest and the highest
    static Sections design(const BandGains& target, double sample_rate)
    {
        DesignGains at{};
        for (std::size_t k = 0; k < POINTS; ++k)
        {
            if (k < band_point(0))
            {
                at[k] = target[0];
                continue;
            }
            const std::size_t above = k - band_point(0);
            const std::size_t band = std::min(above / room_tail::POINTS_PER_OCTAVE, room_tail::BANDS - 2);
            const double share = std::min(static_cast<double>(above - band * room_tail::POINTS_PER_OCTAVE) /
                                              static_cast<double>(room_tail::POINTS_PER_OCTAVE),
                                          1.0);
            at[k] = target[band] + share * (target[band + 1] - target[band]);
        }
        Sections out;
        DesignGains unit;
        unit.fill(1.0);
        solve(at, unit, false, sample_rate, out);
        return out;
    }

    // sections and a broadband gain (returned, dB) whose sum follows `target` (dB, at every design point)
    static double design_with_gain(const DesignGains& target, double sample_rate, Sections& out)
    {
        DesignGains unit;
        unit.fill(1.0);
        return solve(target, unit, true, sample_rate, out);
    }

    // sections and a broadband gain (returned, dB) whose sum follows `target` with the smallest error relative to
    // `total`, the whole loss a delay must meet [PVS19] eq. 13-14: an error near 0 dB moves the reverberation time far
    // more than one far below
    static double design_relative(const DesignGains& target, const DesignGains& total, double sample_rate,
                                  Sections& out)
    {
        DesignGains weights;
        for (std::size_t k = 0; k < POINTS; ++k)
            weights[k] = 1.0 / std::abs(total[k]);
        return solve(target, weights, true, sample_rate, out);
    }

    // the cascade's magnitude in dB
    static double response_db(const Sections& sections, double frequency, double sample_rate)
    {
        double db = 0.0;
        for (const auto& s : sections)
            db += section_db(s, frequency, sample_rate);
        return db;
    }

private:
    static constexpr double NEGLIGIBLE_GAIN_DB = 1e-9;
    static constexpr double SINGULAR_PIVOT = 1e-12;
    static constexpr double JACOBIAN_STEP_DB = 0.01; // central difference of a section's response to its gain
    static constexpr int MAX_STEP_HALVINGS = 12;
    static constexpr std::size_t MAX_UNKNOWNS = room_tail::EQ_SECTIONS + 1; // the sections, then the broadband gain
    using Unknowns = std::array<double, MAX_UNKNOWNS>;
    using Jacobian = std::array<Unknowns, POINTS>;

    static BiquadCoefficients section(std::size_t index, double gain_db, double sample_rate)
    {
        return index < room_tail::BANDS ? band(index, gain_db, sample_rate) : shelf(gain_db, sample_rate);
    }

    // first-order high shelf, unity at DC, `gain_db` at Nyquist and half of it at the crossover: the analogue
    // (G s + sqrt(G) W) / (s + sqrt(G) W), bilinear-transformed with W = tan(wc / 2)
    static BiquadCoefficients shelf(double gain_db, double sample_rate)
    {
        BiquadCoefficients c;
        if (std::abs(gain_db) < NEGLIGIBLE_GAIN_DB || room_tail::SHELF_CROSSOVER >= 0.5 * sample_rate)
            return c;
        const double g = std::pow(10.0, gain_db / 20.0);
        const double k = std::sqrt(g) * std::tan(std::numbers::pi * room_tail::SHELF_CROSSOVER / sample_rate);
        c.b0 = (g + k) / (1.0 + k);
        c.b1 = (k - g) / (1.0 + k);
        c.a1 = (k - 1.0) / (1.0 + k);
        return c;
    }

    // [VR19] eq. 2-10
    static BiquadCoefficients band(std::size_t index, double gain_db, double sample_rate)
    {
        BiquadCoefficients c;
        const double centre = room_tail::BAND_CENTRES[index];
        if (std::abs(gain_db) < NEGLIGIBLE_GAIN_DB || centre >= 0.5 * sample_rate)
            return c;
        const double wc = 2.0 * std::numbers::pi * centre / sample_rate;
        const double bandwidth = room_tail::BAND_WIDTH_RATIOS[index] * wc;
        const double g = std::pow(10.0, gain_db / 20.0);
        const double gb = std::pow(10.0, room_tail::EDGE_GAIN_PROPORTION * gain_db / 20.0);
        const double beta = std::sqrt(std::abs(gb * gb - 1.0) / std::abs(g * g - gb * gb)) * std::tan(0.5 * bandwidth);
        const double scale = (1.0 + g * beta) / (1.0 + beta);
        c.b0 = scale;
        c.b1 = scale * -2.0 * std::cos(wc) / (1.0 + g * beta);
        c.b2 = scale * (1.0 - g * beta) / (1.0 + g * beta);
        c.a1 = -2.0 * std::cos(wc) / (1.0 + beta);
        c.a2 = (1.0 - beta) / (1.0 + beta);
        return c;
    }

    static double section_db(const BiquadCoefficients& c, double frequency, double sample_rate)
    {
        const std::complex<double> z1 = std::polar(1.0, -2.0 * std::numbers::pi * frequency / sample_rate);
        const std::complex<double> z2 = z1 * z1;
        const auto h = (c.b0 + c.b1 * z1 + c.b2 * z2) / (1.0 + c.a1 * z1 + c.a2 * z2);
        return 20.0 * std::log10(std::abs(h));
    }

    static DesignGains section_points_db(std::size_t index, double gain_db, double sample_rate)
    {
        const BiquadCoefficients filter = section(index, gain_db, sample_rate);
        DesignGains db;
        for (std::size_t k = 0; k < POINTS; ++k)
            db[k] = section_db(filter, frequency(k), sample_rate);
        return db;
    }

    // weighted least squares: (B^T W^2 B) g = B^T W^2 t, Gaussian elimination with partial pivoting
    static Unknowns least_squares(const Jacobian& b, std::size_t unknowns, const DesignGains& t,
                                  const DesignGains& w)
    {
        std::array<std::array<double, MAX_UNKNOWNS + 1>, MAX_UNKNOWNS> a{};
        for (std::size_t i = 0; i < unknowns; ++i)
            for (std::size_t k = 0; k < POINTS; ++k)
            {
                const double wb = w[k] * w[k] * b[k][i];
                for (std::size_t j = 0; j < unknowns; ++j)
                    a[i][j] += wb * b[k][j];
                a[i][unknowns] += wb * t[k];
            }
        for (std::size_t col = 0; col < unknowns; ++col)
        {
            std::size_t pivot = col;
            for (std::size_t row = col + 1; row < unknowns; ++row)
                if (std::abs(a[row][col]) > std::abs(a[pivot][col]))
                    pivot = row;
            std::swap(a[col], a[pivot]);
            if (std::abs(a[col][col]) < SINGULAR_PIVOT)
                continue;
            for (std::size_t row = col + 1; row < unknowns; ++row)
            {
                const double factor = a[row][col] / a[col][col];
                for (std::size_t j = col; j <= unknowns; ++j)
                    a[row][j] -= factor * a[col][j];
            }
        }
        Unknowns g{};
        for (std::size_t i = unknowns; i-- > 0;)
        {
            double sum = a[i][unknowns];
            for (std::size_t j = i + 1; j < unknowns; ++j)
                sum -= a[i][j] * g[j];
            // a band at or above Nyquist (below 32 kHz) has no filter: its column is empty
            g[i] = std::abs(a[i][i]) < SINGULAR_PIVOT ? 0.0 : sum / a[i][i];
        }
        return g;
    }

    static double weighted_residual(const Unknowns& gains, bool free_broadband, const DesignGains& target,
                                    const DesignGains& weights, double sample_rate, DesignGains& residual)
    {
        for (std::size_t k = 0; k < POINTS; ++k)
            residual[k] = target[k] - (free_broadband ? gains[room_tail::EQ_SECTIONS] : 0.0);
        for (std::size_t m = 0; m < room_tail::EQ_SECTIONS; ++m)
        {
            const DesignGains db = section_points_db(m, gains[m], sample_rate);
            for (std::size_t k = 0; k < POINTS; ++k)
                residual[k] -= db[k];
        }
        double sum = 0.0;
        for (std::size_t k = 0; k < POINTS; ++k)
            sum += weights[k] * weights[k] * residual[k] * residual[k];
        return sum;
    }

    static double solve(const DesignGains& target, const DesignGains& point_weights, bool free_broadband,
                        double sample_rate, Sections& out)
    {
        // a point at or above Nyquist does not exist at this sample rate
        DesignGains weights;
        for (std::size_t k = 0; k < POINTS; ++k)
            weights[k] = frequency(k) < 0.5 * sample_rate ? point_weights[k] : 0.0;
        const std::size_t unknowns = room_tail::EQ_SECTIONS + (free_broadband ? 1 : 0);
        Jacobian jacobian{};
        if (free_broadband)
            for (auto& row : jacobian)
                row[room_tail::EQ_SECTIONS] = 1.0;

        // first estimate: every section's response at the prototype gain, per dB of gain
        for (std::size_t m = 0; m < room_tail::EQ_SECTIONS; ++m)
        {
            const DesignGains up = section_points_db(m, room_tail::PROTOTYPE_GAIN_DB, sample_rate);
            for (std::size_t k = 0; k < POINTS; ++k)
                jacobian[k][m] = up[k] / room_tail::PROTOTYPE_GAIN_DB;
        }
        Unknowns gains = least_squares(jacobian, unknowns, target, weights);

        // refinement: the sections' responses are not proportional to their gains, so the error left is solved again
        // on the local slopes; a step is kept only when it lowers the weighted error
        DesignGains residual;
        double error = weighted_residual(gains, free_broadband, target, weights, sample_rate, residual);
        for (std::size_t iteration = 0; iteration < room_tail::EQ_ITERATIONS; ++iteration)
        {
            for (std::size_t m = 0; m < room_tail::EQ_SECTIONS; ++m)
            {
                const DesignGains up = section_points_db(m, gains[m] + JACOBIAN_STEP_DB, sample_rate);
                const DesignGains down = section_points_db(m, gains[m] - JACOBIAN_STEP_DB, sample_rate);
                for (std::size_t k = 0; k < POINTS; ++k)
                    jacobian[k][m] = (up[k] - down[k]) / (2.0 * JACOBIAN_STEP_DB);
            }
            const Unknowns step = least_squares(jacobian, unknowns, residual, weights);
            bool improved = false;
            double scale = 1.0;
            for (int halving = 0; halving <= MAX_STEP_HALVINGS && !improved; ++halving, scale *= 0.5)
            {
                Unknowns trial;
                for (std::size_t u = 0; u < MAX_UNKNOWNS; ++u)
                    trial[u] = gains[u] + scale * step[u];
                DesignGains trial_residual;
                const double trial_error =
                    weighted_residual(trial, free_broadband, target, weights, sample_rate, trial_residual);
                if (trial_error < error)
                {
                    gains = trial;
                    residual = trial_residual;
                    error = trial_error;
                    improved = true;
                }
            }
            if (!improved)
                break;
        }
        for (std::size_t m = 0; m < room_tail::EQ_SECTIONS; ++m)
            out[m] = section(m, gains[m], sample_rate);
        return free_broadband ? gains[room_tail::EQ_SECTIONS] : 0.0;
    }
};
} // namespace grms
