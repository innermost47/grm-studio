// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How fast two modes of different fields at the same frequency exchange their energy (g, 1/s), solved from two
// measurements of [A15]:
// - a coupled mode reaches its maximum 209 ms after the strike (Table 4.4): two tuned modes hand over all their energy
//   in a quarter of their exchange, pi / (2 g);
// - a D4 strike with its neighbours free carries 4.7 dB more energy on average than with them damped (Table 4.7, four
//   handpans, their spread as the sigma): instruments/handpan/sympathy_probe.hpp renders both to compare.
// And the instrument's mistuning: the measured beatings, the coupling taken out (instruments/handpan/mistuning.hpp).
#pragma once

#include <cmath>
#include <numbers>
#include <numeric>
#include <stdexcept>

#include "constants/handpan/sympathy.hpp"
#include "grm.hpp"
#include "instruments/handpan/mistuning.hpp"
#include "instruments/handpan/participation_network.hpp"
#include "instruments/handpan/sympathy_probe.hpp"
#include "kit/network.hpp"
#include "models/measured.hpp"

namespace grms::handpan
{
class SympathyNetwork
{
public:
    // the coupling rate solved once for the whole program (its inputs are measurements)
    static const Measured& shared()
    {
        static const Measured solved = solve();
        return solved;
    }

    // the onset of a coupled mode, true within its resolution, earlier rather than later [A15 Table 4.4]
    static grm::Measurement coupled_onset()
    {
        return network::between(SYMPATHY_COUPLED_ONSET - SYMPATHY_ONSET_RESOLUTION, SYMPATHY_COUPLED_ONSET);
    }

    // the coupling the onset alone gives (two tuned modes hand over their energy in pi / (2 g)): what the mistuning
    // is solved with, before the energy gain joins it
    static double onset_coupling_rate() { return std::numbers::pi / (2.0 * coupled_onset().value); }

    // the mistuning of an instrument, the coupling taken out of the measured beatings
    static double instrument_mistuning() { return Mistuning::spread(onset_coupling_rate()); }

    // the measured gain: the mean of the four handpans and their standard deviation (dB)
    static Measured measured_gain_db()
    {
        const auto n = static_cast<double>(SYMPATHY_ENERGY_GAINS_DB.size());
        const double mean =
            std::accumulate(SYMPATHY_ENERGY_GAINS_DB.begin(), SYMPATHY_ENERGY_GAINS_DB.end(), 0.0) / n;
        double variance = 0.0;
        for (const double g : SYMPATHY_ENERGY_GAINS_DB)
            variance += (g - mean) * (g - mean) / (n - 1);
        return {mean, std::sqrt(variance)};
    }

    static Measured solve()
    {
        const SympathyProbe probe(ParticipationNetwork::shared(), instrument_mistuning());
        const Measured gain_db = measured_gain_db();
        grm::Network net;
        net.add_node("g", 7.0);
        net.add_node("onset", SYMPATHY_COUPLED_ONSET);
        net.add_node("gain", std::pow(10.0, gain_db.value / 10.0));
        // two tuned modes hand over their energy in a quarter of their exchange: onset g = pi / 2
        net.add_log("energy handed over", {{"onset", 1}, {"g", 1}}, std::log10(std::numbers::pi / 2.0), 1e-9);
        const int ig = net.index("g"), igain = net.index("gain");
        net.add_fn(
            "energy the neighbours add", {"g", "gain"},
            [&probe, ig, igain](const grm::Values& v) {
                return probe.energy_gain(v[ig]) / 10.0 - std::log10(v[igain]);
            },
            1e-4);
        // an energy ratio in dB is a tenth of a dex
        const auto r = net.solve(
            {{"gain", {std::pow(10.0, gain_db.value / 10.0), gain_db.spread / 10.0}}, {"onset", coupled_onset()}});
        if (!r.converged)
            throw std::runtime_error("the sympathy network did not converge");
        return network::measured(r, net, "g");
    }
};
} // namespace grms::handpan
