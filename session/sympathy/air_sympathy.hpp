// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The sympathy of every instrument of the room with every other, through its air: one module for all of them, each
// instrument telling only its modes (models/resonance.hpp, session/instrument_voice.hpp). A mode of an instrument
// moves air, U = S_m Re z_m (S_m its radiating area, z_m its complex velocity); a compact source's pressure at r is
// p = rho / (4 pi r) dU/dt, heard r / c later (the radiation the instruments already sound with). That pressure pushes
// a mode of another instrument through the area it radiates with (reciprocity): M_n dv_n/dt += S_n p, M_n its modal
// mass. Near resonance the drive keeps its positive-frequency half:
//     dz_n/dt += kappa z_m,   kappa = i w_m rho S_n S_m exp(-i w_m r / c) / (8 pi r M_n),
// whose real part goes as sin(kr) / kr (the mutual radiation resistance of two sources) and imaginary part as
// cos(kr) / kr (their reactance). The same pressure acts back on its own source: rho w^2 S^2 / (8 pi c M) is the decay
// a mode's radiation gives it, part of its whole decay a. A radiating area that would take more than a (an instrument's
// sound model can overestimate it: a plate's bending waves below coincidence cancel more than its parts' sum says) is
// held to the area that takes a, sqrt(8 pi c M a) / (w sqrt(rho)): the air cannot drain more than the mode loses.
// Within one instrument the air is not added: its own coupling (the hand pan's shell,
// [A15]) is measured with it.
// Only pairs that drive each other audibly are kept (constants/air_sympathy.hpp): a short list, designed on the
// message thread when an instrument moves. On the audio thread each pair exchanges over a stretch of T seconds, the
// states known at its end: z_n += kappa z_m (exp(lambda T) - 1) / lambda, lambda = i (w_n - w_m) - (a_n - a_m),
// exact for a weak coupling whatever the detuning and the stretch. That factor is worked out when the pairs are, for
// the stretch the graph plays most (its block); another stretch (a block cut where a finger waits) works it out again.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>

#include "constants/air_sympathy.hpp"
#include "models/air_coupling.hpp"
#include "models/instrument_placement.hpp"
#include "models/resonance.hpp"
#include "models/sympathy_design.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/frame.hpp"
#include "session/instrument_voice.hpp"

namespace grms
{
class AirSympathy
{
public:
    // the rate a mode `from` at `distance` (m) drives mode `to` through air of `density` (kg/m3) where sound goes at
    // `sound_speed` (m/s): kappa (1/s)
    static std::complex<double> rate(const Resonance& to, const Resonance& from, double distance, double density,
                                     double sound_speed)
    {
        const double w = from.angular_frequency;
        const double size = w * density * radiating_area(to, density, sound_speed) *
                            radiating_area(from, density, sound_speed) /
                            (8.0 * std::numbers::pi * distance * to.modal_mass);
        return std::complex<double>(0.0, size) * std::polar(1.0, -w * distance / sound_speed);
    }

    // the area mode `r` moves air with: its own, at most the one whose radiation takes its whole decay
    static double radiating_area(const Resonance& r, double density, double sound_speed)
    {
        const double draining = std::sqrt(8.0 * std::numbers::pi * sound_speed * r.modal_mass * r.decay_rate / density) /
                                r.angular_frequency;
        return std::min(r.radiating_area, draining);
    }

    // the decay mode `r`'s radiation gives it (1/s)
    static double radiation_decay(const Resonance& r, double density, double sound_speed)
    {
        const double area = radiating_area(r, density, sound_speed);
        return density * r.angular_frequency * r.angular_frequency * area * area /
               (8.0 * std::numbers::pi * sound_speed * r.modal_mass);
    }

    // how much of its own amplitude `from` drives `to` to, held steady
    static double transfer(const Resonance& to, const Resonance& from, std::complex<double> kappa)
    {
        return std::abs(kappa) / std::hypot(to.angular_frequency - from.angular_frequency, to.decay_rate);
    }

    // every pair of modes of two instruments `placed` (each with its `resonances`, at its points) that drive each
    // other audibly through air of `density` and `sound_speed`, their exchange worked out for stretches of `stretch`
    // seconds (0: none)
    static SympathyDesign design(std::span<const InstrumentPlacement> placed,
                                 std::span<const std::vector<Resonance>> resonances, double density,
                                 double sound_speed, double stretch = 0.0)
    {
        SympathyDesign design;
        design.stretch = stretch;
        const std::size_t count = std::min(placed.size(), resonances.size());
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b)
                for (const Resonance& ra : resonances[a])
                    for (const Resonance& rb : resonances[b])
                    {
                        const double distance = between(at(placed[a], ra), at(placed[b], rb));
                        if (distance <= 0.0 || !playable(ra) || !playable(rb))
                            continue;
                        const std::complex<double> to_a = rate(ra, rb, distance, density, sound_speed);
                        const std::complex<double> to_b = rate(rb, ra, distance, density, sound_speed);
                        if (transfer(ra, rb, to_a) < air_sympathy::TRANSFER_MIN &&
                            transfer(rb, ra, to_b) < air_sympathy::TRANSFER_MIN)
                            continue;
                        const double wa = ra.angular_frequency, wb = rb.angular_frequency;
                        design.couplings.push_back({a, ra.index, b, rb.index, wa, ra.decay_rate, wb, rb.decay_rate,
                                                    to_a, to_b, over(wa, ra.decay_rate, wb, rb.decay_rate, stretch),
                                                    over(wb, rb.decay_rate, wa, ra.decay_rate, stretch)});
                    }
        return design;
    }

    // audio thread: the coupled modes of `voices` exchange over the `seconds` just rendered
    static void exchange(const SympathyDesign& design, std::span<InstrumentVoice* const> voices, double seconds)
    {
        for (const AirCoupling& c : design.couplings)
        {
            if (c.instrument_a >= voices.size() || c.instrument_b >= voices.size())
                continue;
            InstrumentVoice& a = *voices[c.instrument_a];
            InstrumentVoice& b = *voices[c.instrument_b];
            const std::complex<double> za = a.resonance(c.index_a), zb = b.resonance(c.index_b);
            const bool known = seconds == design.stretch;
            const std::complex<double> over_a =
                known ? c.over_a : over(c.frequency_a, c.decay_a, c.frequency_b, c.decay_b, seconds);
            const std::complex<double> over_b =
                known ? c.over_b : over(c.frequency_b, c.decay_b, c.frequency_a, c.decay_a, seconds);
            a.excite(c.index_a, c.to_a * zb * over_a);
            b.excite(c.index_b, c.to_b * za * over_b);
        }
    }

private:
    // (exp(lambda T) - 1) / lambda, lambda = i (w_n - w_m) - (a_n - a_m); T as lambda T vanishes
    static std::complex<double> over(double w_n, double a_n, double w_m, double a_m, double seconds)
    {
        const std::complex<double> lambda(-(a_n - a_m), w_n - w_m);
        const std::complex<double> phase = lambda * seconds;
        if (std::abs(phase) < SERIES_BELOW)
            return seconds * (1.0 + 0.5 * phase);
        return (std::exp(phase) - 1.0) / lambda;
    }

    // a resonance's point in the room
    static Vector3 at(const InstrumentPlacement& instrument, const Resonance& r)
    {
        const Vector3 local = r.point < instrument.points.size() ? instrument.points[r.point].pose.position
                                                                 : Vector3{};
        return Frame(instrument.pose).to_room(local);
    }

    // a mode the air can drive: it rings, it has a mass
    static bool playable(const Resonance& r) { return r.angular_frequency > 0.0 && r.modal_mass > 0.0; }

    static double between(const Vector3& p, const Vector3& q)
    {
        const double dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    // below this |lambda T| the first two terms of the series are exact to the double
    static constexpr double SERIES_BELOW = 1e-8;
};
} // namespace grms
