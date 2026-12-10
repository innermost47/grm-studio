// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bank of damped complex oscillators, one per mode of a vibrating body (a tone field, a string, a soundboard). Each
// oscillator z is the mode's velocity (its real part, m/s); its acceleration is (i w - a) z, exact, never a difference
// of samples. An exciter adds to the velocity, so a body struck while it rings keeps ringing. It reads its modes
// (models/modal_mode.hpp) at each step: a new model changes them while the oscillators keep their state.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>

#include "models/modal_mode.hpp"

namespace grms
{
template <std::size_t Modes>
class ModalBank
{
public:
    using Factors = std::array<double, Modes>;

    // an exciter gives mode `mode` this velocity (m/s), added to what it already has
    void kick(std::size_t mode, double velocity) { re_[mode] += velocity; }

    // mode `mode`'s complex velocity, and a change of it (a drive in phase with the oscillator: the air of the room)
    std::complex<double> state(std::size_t mode) const { return {re_[mode], im_[mode]}; }
    void add(std::size_t mode, std::complex<double> change)
    {
        re_[mode] += change.real();
        im_[mode] += change.imag();
    }

    // advances one sample: the volume acceleration (m3/s2) of all the modes, what the listener hears
    double step(const std::array<ModalMode, Modes>& modes)
    {
        double acceleration = 0.0;
        for (std::size_t m = 0; m < Modes; ++m)
        {
            const ModalMode& mode = modes[m];
            const double re = (re_[m] * mode.rotation_re - im_[m] * mode.rotation_im) * keep_[m];
            im_[m] = (re_[m] * mode.rotation_im + im_[m] * mode.rotation_re) * keep_[m];
            re_[m] = re;
            acceleration -= mode.radiating_area * (mode.angular_frequency * im_[m] + mode.decay_rate * re_[m]);
        } // Re((i w - a) z), times the air the mode moves
        return acceleration;
    }

    // a mode's velocity (m/s): the real part of its oscillator
    double velocity(std::size_t mode) const { return re_[mode]; }

    // a mode's amplitude (m/s): the modulus of its complex velocity
    double amplitude(std::size_t mode) const { return std::hypot(re_[mode], im_[mode]); }

    // something laid on the body (a finger, a damper): what is left of each mode after a sample, until released
    void damp(const Factors& keep) { keep_ = keep; }
    void release() { keep_.fill(1.0); }

    void silence()
    {
        re_.fill(0.0);
        im_.fill(0.0);
        release();
    }

    // mode m of `a` and mode n of `b` exchange their energy over one sample: their complex amplitudes turn into each
    // other, (za, zb) <- (cos za + i sin zb, i sin za + cos zb), which keeps |za|^2 + |zb|^2
    template <std::size_t OtherModes>
    static void exchange(ModalBank& a, std::size_t m, ModalBank<OtherModes>& b, std::size_t n, double cos_angle,
                         double sin_angle)
    {
        const double ar = a.re_[m], ai = a.im_[m], br = b.re_[n], bi = b.im_[n];
        a.re_[m] = cos_angle * ar - sin_angle * bi;
        a.im_[m] = cos_angle * ai + sin_angle * br;
        b.re_[n] = cos_angle * br - sin_angle * ai;
        b.im_[n] = cos_angle * bi + sin_angle * ar;
    }

private:
    template <std::size_t>
    friend class ModalBank;

    static Factors unity()
    {
        Factors k{};
        k.fill(1.0);
        return k;
    }

    Factors re_{}, im_{};
    Factors keep_ = unity();
};
} // namespace grms
