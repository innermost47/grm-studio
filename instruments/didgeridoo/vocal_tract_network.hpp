// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The vocal tract of a didgeridoo player, solved from what [T06] and [T05] measured just inside the lips while playing
// (constants/didgeridoo/vocal_tract.hpp), in the shape of [F06] Fig. 2(d): series-resonant branches in parallel with
// the glottis and the lungs (models/vocal_tract.hpp). The glottis is the inertance rho l / A of the adducted folds,
// the lungs a resistance [F06] II A (model values; the area solved, below).
//
// Tongue high: three maxima at about 1.5, 2.1 and 2.8 kHz [T06], the first about 8 MPa s/m3 high [T06] Fig. 4(d), the
// others between 2 and 10 [T06]; the formant at 1.8 kHz, a minimum of the tract [T05]. A maximum stands where the
// admittance turns real, just below the resonance of a branch: three branches, each resonance written as its maximum
// times (1 + a gap), so that the maximum stays below it. Their gaps, qualities and impedances are hidden nodes, found
// from what is measured. Nothing measured says how broad the maxima are: the qualities and impedances stay near [F06]'s
// model values, within a factor of two and of four (a weak prior the measurements outweigh, a choice).
//
// Tongue low: "no strong impedance maxima", about 1 MPa s/m3 [T06] Fig. 7. Only that level is measured: the same
// cavities with their branches' impedances scaled down by one factor, until the largest maximum between 1 and 3 kHz
// is about 1 MPa s/m3 (a choice).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <map>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/vocal_tract.hpp"
#include "grm.hpp"
#include "kit/network.hpp"
#include "models/air_conditions.hpp"
#include "models/vocal_tract.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/resonators/vocal_tract_impedance.hpp"

namespace grms::didgeridoo
{
class VocalTractNetwork
{
public:
    static constexpr std::size_t BRANCHES = HIGH_TONGUE_PEAKS.size();

    static VocalTract high_tongue(const AirConditions& air = {})
    {
        const double density = AirDensity::of(air);
        grm::Network net;
        std::vector<std::string> nodes; // every node: each relation reads the whole tract
        const auto add = [&](const std::string& name, double start) {
            net.add_node(name, start);
            nodes.push_back(name);
            return net.index(name);
        };
        std::map<std::string, grm::Measurement> measured;
        std::array<int, BRANCHES> peaks{}, heights{};
        for (std::size_t i = 0; i < BRANCHES; ++i)
        {
            add(at("quality", i), START_QUALITY);
            add(at("gap", i), START_GAP);
            add(at("impedance", i), START_IMPEDANCE);
            peaks[i] = add(at("peak", i), HIGH_TONGUE_PEAKS[i]);
            heights[i] = add(at("height", i), HIGH_TONGUE_FIRST_PEAK.value);
            measured[at("peak", i)] = about(HIGH_TONGUE_PEAKS[i]);
            measured[at("height", i)] =
                i == 0 ? network::measurement(HIGH_TONGUE_FIRST_PEAK) : network::between(TRACT_PEAKS.low, TRACT_PEAKS.high);
            measured[at("quality", i)] = network::between(START_QUALITY / 2.0, START_QUALITY * 2.0);
            measured[at("impedance", i)] = network::between(START_IMPEDANCE / 4.0, START_IMPEDANCE * 4.0);
        }
        const int formant = add("formant", HIGH_DRONE_FORMANT);
        measured["formant"] = about(HIGH_DRONE_FORMANT);
        const int glottis = add("glottal area", GLOTTAL_AREA);
        measured["glottal area"] = network::between(GLOTTAL_AREA / 2.0, GLOTTAL_AREA * 2.0);

        const auto tract = [&net, density, glottis](const grm::Values& v) {
            VocalTract t{{}, density * GLOTTAL_LENGTH / v[glottis], LUNG_RESISTANCE};
            for (std::size_t i = 0; i < BRANCHES; ++i)
                t.branches.push_back({v[net.index(at("peak", i))] * (1.0 + v[net.index(at("gap", i))]),
                                      v[net.index(at("quality", i))], v[net.index(at("impedance", i))]});
            return t;
        };
        for (std::size_t i = 0; i < BRANCHES; ++i)
        {
            const int peak = peaks[i], height = heights[i];
            // at a maximum the admittance is real, and the impedance is its inverse
            net.add_fn(
                at("maximum ", i), nodes,
                [=](const grm::Values& v) {
                    const Complex y = VocalTractImpedance::admittance(tract(v), TWO_PI * v[peak]);
                    return y.imag() / y.real();
                },
                EXACT);
            net.add_fn(
                at("height ", i), nodes,
                [=](const grm::Values& v) {
                    const Complex y = VocalTractImpedance::admittance(tract(v), TWO_PI * v[peak]);
                    return std::log10(1.0 / y.real()) - std::log10(v[height]);
                },
                EXACT);
        }
        // the formant is a minimum: the impedance's slope is zero there
        net.add_fn(
            "formant", nodes,
            [=](const grm::Values& v) { return VocalTractImpedance::log_slope(tract(v), TWO_PI * v[formant]).real(); },
            EXACT);

        const grm::Result r = net.solve(measured, SOLVER_STEPS);
        if (!r.converged)
            throw std::runtime_error("the vocal tract network did not converge");
        return tract(grm::Values{r.values});
    }

    static VocalTract low_tongue(const AirConditions& air = {})
    {
        const VocalTract high = high_tongue(air);
        const auto scaled = [&](double factor) {
            VocalTract t = high;
            for (TractBranch& branch : t.branches)
                branch.impedance *= factor;
            return t;
        };
        grm::Network net;
        net.add_node("factor", 1.0);
        net.add_node("level", LOW_TONGUE_LEVEL);
        const int factor = net.index("factor"), level = net.index("level");
        net.add_fn(
            "largest maximum", {"factor", "level"},
            [=](const grm::Values& v) {
                return std::log10(largest(scaled(v[factor]))) - std::log10(v[level]);
            },
            EXACT);
        const grm::Result r = net.solve({{"level", {LOW_TONGUE_LEVEL, LEVEL_SPREAD}}}, SOLVER_STEPS);
        if (!r.converged)
            throw std::runtime_error("the low tongue's network did not converge");
        return scaled(r["factor"]);
    }

private:
    using Complex = std::complex<double>;
    static constexpr double TWO_PI = 2.0 * std::numbers::pi;
    static constexpr int SOLVER_STEPS = 200;
    static constexpr double EXACT = 1e-9; // the sigma of a relation that must hold
    // the level of the low tongue, "about 1 MPa": to half its last digit, +- 0.5 MPa, in dex
    static constexpr double LEVEL_SPREAD = 0.176;
    // where the hidden nodes start: [F06] Table I's quality and impedance, each resonance 15 % above its maximum
    static constexpr double START_QUALITY = 10.0;
    static constexpr double START_IMPEDANCE = 4.0e6; // Pa s/m3
    static constexpr double START_GAP = 0.15;
    static constexpr double LEVEL_STEP = 1.0; // Hz, where the largest maximum is sought

    static std::string at(const char* name, std::size_t i) { return name + std::to_string(i); }

    // a frequency given as "about": to half its last digit
    static grm::Measurement about(double hertz) { return {hertz, std::log10(1.0 + ABOUT_FREQUENCY / hertz)}; }

    // the largest impedance between 1 and 3 kHz, where formants are measured
    static double largest(const VocalTract& tract)
    {
        double top = 0.0;
        for (double f = QUALITY_BAND_LOW; f <= 3000.0; f += LEVEL_STEP)
            top = std::max(top, std::abs(VocalTractImpedance::of(tract, TWO_PI * f)));
        return top;
    }
};
} // namespace grms::didgeridoo
