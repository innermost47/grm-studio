// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The network of a finger strike: the finger's mass lands on its pulp, which pushes the body for the pulp's force
// transient and bounces back with what it did not dissipate. The pulp hardens as it is pressed (its stiffness grows
// with the force): a faster finger presses harder, for a shorter time. The pulp's measurements were made on taps at
// the reference velocity [K06, J03] (constants/finger.hpp): the network holds that tap too, and both share the finger
// and its pulp.
#pragma once

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>

#include "constants/finger.hpp"
#include "grm.hpp"
#include "kit/network.hpp"
#include "models/finger_strike.hpp"

namespace grms
{
class FingerStrikeNetwork
{
public:
    // the strike of a fingertip landing at `velocity` (m/s)
    static FingerStrike solve(double velocity)
    {
        using namespace finger;
        if (!(velocity > 0.0))
            throw std::invalid_argument("a strike needs a positive fingertip velocity");

        grm::Network net;
        for (auto [name, start] : {std::pair{"m", START_MASS},
                                   {"e", START_RESTITUTION},
                                   {"bounce", START_BOUNCE},
                                   {"dissipated", PULP_ENERGY_DISSIPATED.value},
                                   {"b", START_PULP_HARDENING},
                                   {"deflection_step", START_DEFLECTION_STEP}})
            net.add_node(name, start);
        // the energy the pulp keeps comes back: e^2 + dissipated = 1
        net.add_sum("restitution", {{"e", 1}, {"dissipated", 1}}, 1.0, 1e-9, {{"e", 2.0}});
        net.add_sum("bounce", {{"bounce", 1}, {"e", -1}}, 1.0, 1e-9);
        // doubling the force presses the pulp one step deeper: b = ln(2) / step
        net.add_log("pulp hardening step", {{"b", 1}, {"deflection_step", 1}}, std::log10(std::log(PULP_FORCE_RATIO)),
                    1e-9);
        add_impact(net, "_ref", TAP_VELOCITY.value);
        add_impact(net, "", velocity);

        const auto r =
            net.solve({{"m", network::between(MASS_MIN, MASS_MAX)},
                       {"dissipated", network::measurement(PULP_ENERGY_DISSIPATED)},
                       {"deflection_step", network::between(PULP_DEFLECTION_STEP_MIN, PULP_DEFLECTION_STEP_MAX)},
                       {"v_ref", network::measurement(TAP_VELOCITY)},
                       {"tc_ref", network::between(PULP_CONTACT_MIN, PULP_CONTACT_MAX)},
                       {"v", {velocity, 1e-9}}});
        if (!r.converged)
            throw std::runtime_error("the strike network did not converge");

        const auto measured = [&](const char* node) { return network::measured(r, net, node); };
        return {velocity, measured("tc"), measured("J"), measured("F"), measured("k"), measured("e"), measured("b")};
    }

private:
    // one impact of the finger (mass m, restitution "bounce" = 1 + e, pulp hardening b, all shared) landing at node
    // v<suffix>: its impulse J, peak force F, pulp stiffness k and contact time tc, suffixed
    static void add_impact(grm::Network& net, const std::string& suffix, double velocity_start)
    {
        using namespace finger;
        const auto node = [&](const char* name) { return name + suffix; };
        for (auto [name, start] : {std::pair{"v", velocity_start},
                                   {"J", START_IMPULSE},
                                   {"F", START_PEAK_FORCE},
                                   {"k", START_PULP_STIFFNESS},
                                   {"tc", START_CONTACT_TIME}})
            net.add_node(node(name), start);
        // the body takes the finger's momentum and what bounces back: J = m v (1 + e)
        net.add_log("impulse" + suffix, {{node("J"), 1}, {"m", -1}, {node("v"), -1}, {"bounce", -1}}, 0.0, 1e-9);
        // a half-sine pulse of area J and length tc peaks at pi J / (2 tc)
        net.add_log("peak force" + suffix, {{node("F"), 1}, {node("J"), -1}, {node("tc"), 1}},
                    std::log10(std::numbers::pi / 2.0), 1e-9);
        // an exponential pulp, F = a exp(b d), is as stiff as it is loaded: k = b F
        net.add_log("pulp hardening" + suffix, {{node("k"), 1}, {"b", -1}, {node("F"), -1}}, 0.0, 1e-9);
        // a mass on a spring stays in contact for half a period: tc = pi sqrt(m / k)
        net.add_log("pulp contact" + suffix, {{node("tc"), 1}, {"m", -0.5}, {node("k"), 0.5}},
                    std::log10(std::numbers::pi), 1e-9);
    }
};
} // namespace grms
