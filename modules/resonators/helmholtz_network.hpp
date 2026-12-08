// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The network of a Helmholtz resonator [KF00]: the air inside a vessel and the plug of air in its opening. Its
// frequency is measured, its neck rarely is: the network gives the effective neck that the measured frequency asks of
// the published vessel (models/helmholtz_vessel.hpp), and the losses that neck radiates.
#pragma once

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

#include "constants/acoustics.hpp"
#include "constants/air.hpp"
#include "grm.hpp"
#include "kit/network.hpp"
#include "models/helmholtz_cavity.hpp"
#include "models/helmholtz_vessel.hpp"
#include "models/measured.hpp"

namespace grms
{
// the cavity of `vessel` whose air mode is measured at `resonance` (Hz), in air at `temperature` (K)
inline HelmholtzCavity solve_helmholtz(const HelmholtzVessel& vessel, const Measured& resonance,
                                       double temperature = air::ROOM_TEMPERATURE)
{
    using namespace acoustics;
    grm::Network net;
    net.add_node("T", temperature, false, true);
    for (auto [name, start] : {std::pair{"c", HELMHOLTZ_START_SPEED_OF_SOUND},
                               {"V", HELMHOLTZ_START_VOLUME},
                               {"s", HELMHOLTZ_START_SHAPE},
                               {"D", vessel.diameter.value},
                               {"H", vessel.height.value},
                               {"K", HELMHOLTZ_START_NECK_CONDUCTANCE},
                               {"fH", resonance.value},
                               {"r", HELMHOLTZ_START_NECK_RADIATION},
                               {"Q", HELMHOLTZ_START_QUALITY_FACTOR},
                               {"t60", HELMHOLTZ_START_T60}})
        net.add_node(name, start);

    // c^2 = gamma R T / M
    net.add_log("speed of sound", {{"c", 2}, {"T", -1}},
                std::log10(air::HEAT_CAPACITY_RATIO * air::MOLAR_GAS_CONSTANT / air::MOLAR_MASS), 1e-9);
    net.add_log("cavity volume", {{"V", 1}, {"s", -1}, {"D", -2}, {"H", -1}}, 0.0, 1e-9);
    // fH = c / (2 pi) sqrt(K / V), K = S / L'
    net.add_log("Helmholtz", {{"fH", 1}, {"c", -1}, {"K", -0.5}, {"V", 0.5}}, -std::log10(2.0 * std::numbers::pi),
                1e-9);
    // Q = r sqrt(V / K^3)
    net.add_log("neck radiation", {{"Q", 1}, {"r", -1}, {"V", -0.5}, {"K", 1.5}}, 0.0, 1e-9);
    // energy falls 60 dB in T60 = ln(1000) Q / (pi f)
    net.add_log("decay", {{"t60", 1}, {"Q", -1}, {"fH", 1}}, std::log10(std::log(1000.0) / std::numbers::pi), 1e-9);

    const auto r = net.solve({{"D", network::measurement(vessel.diameter)},
                              {"H", network::measurement(vessel.height)},
                              {"s", network::between(vessel.shape_low, vessel.shape_high)},
                              {"r", network::between(vessel.neck_radiation_low, vessel.neck_radiation_high)},
                              {"fH", network::measurement(resonance)}});
    if (!r.converged)
        throw std::runtime_error("the Helmholtz network did not converge");

    const auto measured = [&](const char* node) { return network::measured(r, net, node); };
    return {measured("fH"), measured("t60"), measured("Q"), measured("V"), measured("K"), r["c"]};
}
} // namespace grms
