// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a scene costs the audio thread, as a GRM network: a block of B samples costs B (tail + S source + S P path)
// seconds, S sources of P paths each (models/cost_model.hpp). Solved from scenes measured on the machine
// (models/cost_case.hpp), each weighed by how well its median is known; then any scene's cost predicted, with its
// spread. How far a measured scene stands from its prediction, in sigmas, is what grm::discover::hidden_node judges:
// whether the model misses something (a cache outgrown, a core slowing down) where it is asked to predict (ticket 10).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>

#include "grm.hpp"
#include "kit/network.hpp"
#include "models/cost_case.hpp"
#include "models/cost_model.hpp"
#include "models/measured.hpp"

namespace grms
{
class CostNetwork
{
public:
    // the model of the measured scenes: needs the tail alone and one source at two counts of paths at least
    static CostModel solve(std::span<const CostCase> cases)
    {
        if (cases.size() < 3)
            throw std::invalid_argument("CostNetwork: three measured scenes at least");
        grm::Network net;
        const double guess = 1e-8; // s per sample
        net.add_node("tail", guess);
        net.add_node("source", guess);
        net.add_node("path", guess);
        std::map<std::string, grm::Measurement> measured;
        for (std::size_t i = 0; i < cases.size(); ++i)
        {
            const CostCase& c = cases[i];
            const std::string cost = "cost_" + std::to_string(i);
            net.add_node(cost, c.cost.median);
            measured[cost] = {c.cost.median, sigma_dex(c)};
            const int it = net.index("tail"), is = net.index("source"), ip = net.index("path"), ic = net.index(cost);
            const auto block = static_cast<double>(c.block), sources = static_cast<double>(c.sources),
                       paths = static_cast<double>(c.sources * c.paths);
            net.add_fn(
                "cost of scene " + std::to_string(i), {"tail", "source", "path", cost},
                [=](const grm::Values& v) {
                    return std::log10(v[ic]) - std::log10(block * (v[it] + sources * v[is] + paths * v[ip]));
                },
                1e-9);
        }
        const grm::Result result = net.solve(measured);
        return {network::measured(result, net, "tail"), network::measured(result, net, "source"),
                network::measured(result, net, "path")};
    }

    // what a block of `block` samples costs with `sources` sources of `paths` paths each: seconds, relative spread
    static Measured predict(const CostModel& model, std::size_t sources, std::size_t paths, int block)
    {
        const auto b = static_cast<double>(block), s = static_cast<double>(sources),
                   p = static_cast<double>(sources * paths);
        const double value = b * (model.tail.value + s * model.source.value + p * model.path.value);
        const double tail = model.tail.value * model.tail.spread, source = s * model.source.value * model.source.spread,
                     path = p * model.path.value * model.path.spread;
        return {value, b * std::sqrt(tail * tail + source * source + path * path) / value};
    }

    // how far a measured scene stands from the model's prediction, in sigmas (both spreads together), in dex
    static double residual(const CostModel& model, const CostCase& measured)
    {
        const Measured predicted = predict(model, measured.sources, measured.paths, measured.block);
        const double sigma = std::hypot(sigma_dex(measured), predicted.sigma_dex());
        return (std::log10(measured.cost.median) - std::log10(predicted.value)) / sigma;
    }

private:
    // how well a scene's median is known, in dex; never zero (a median of identical runs is still one machine's)
    static double sigma_dex(const CostCase& c)
    {
        constexpr double FLOOR = 1e-6;
        return std::max(FLOOR, c.cost.median_sigma / c.cost.median / std::numbers::ln10);
    }
};
} // namespace grms
