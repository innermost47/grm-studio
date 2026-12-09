// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The fingers on a body: the force pulses under way (modules/exciters/finger/finger_pulse.hpp). Below a body's highest
// mode, its answer to that force is in the modes its bank plays; above it, a plate answers as an infinite plate does
// on average (the mean-value theorem of Skudrzyk; Cremer & Heckl): each pulse is heard through a high-pass at its
// body's highest mode, the residual of the modes. A fixed number of pulses at once, nothing allocated: when every slot
// is busy, the pulse nearest its end gives its place.
#pragma once

#include <array>
#include <cstddef>

#include "constants/finger.hpp"
#include "models/biquad_coefficients.hpp"
#include "models/finger_impact.hpp"
#include "modules/exciters/finger/finger_pulse.hpp"

namespace grms
{
class FingerContacts
{
public:
    // a finger lands (FingerPulse::start); a pulse without length, impact or force is silent
    void press(int length, const FingerImpact* impact, const BiquadCoefficients* residual = nullptr, int tail = 0,
               double left_gain = 1.0, double right_gain = 1.0)
    {
        if (length <= 0 || impact == nullptr || impact->peak_force <= 0.0)
            return;
        FingerPulse* slot = &pulses_[0];
        for (FingerPulse& p : pulses_)
        {
            if (p.remaining() <= 0)
            {
                slot = &p;
                break;
            }
            if (p.remaining() < slot->remaining())
                slot = &p;
        }
        slot->start(length, impact, residual, tail, left_gain, right_gain);
    }

    // the force on the body the listener hears during this sample (N), then one sample on; the same force from where
    // each finger landed is added to `left` and `right`
    double step(double& left, double& right)
    {
        double force = 0.0;
        for (FingerPulse& p : pulses_)
            if (p.remaining() > 0)
                force += p.next(left, right);
        return force;
    }

    double step()
    {
        double left = 0.0, right = 0.0;
        return step(left, right);
    }

    bool idle() const
    {
        for (const FingerPulse& p : pulses_)
            if (p.remaining() > 0)
                return false;
        return true;
    }

    void release() { pulses_ = {}; }

private:
    std::array<FingerPulse, static_cast<std::size_t>(finger::MAX_CONTACTS)> pulses_{};
};
} // namespace grms
