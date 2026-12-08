// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What every GRM network of the studio shares: a sourced value given to a network, a solved node read back as a
// Measured, a value known only to lie between two bounds.
#pragma once

#include <cmath>
#include <cstddef>
#include <string>

#include "grm.hpp"
#include "models/measured.hpp"

namespace grms::network
{
// a sourced positive value as a network measures it
inline grm::Measurement measurement(const Measured& source)
{
    return {source.value, source.sigma_dex()};
}

// a solved positive node, with its relative uncertainty
inline Measured measured(const grm::Result& result, const grm::Network& net, const std::string& node)
{
    const auto i = static_cast<std::size_t>(net.index(node));
    return {result.values[i], result.uncertainty[i]};
}

// a positive value known to lie between two bounds: their geometric mean, with half their ratio as sigma (in dex),
// so that each bound stands one sigma away from it
inline grm::Measurement between(double low, double high)
{
    return {std::sqrt(low * high), 0.5 * std::fabs(std::log10(high / low))};
}
} // namespace grms::network
