// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The fingers' pulses are GRM Hand Pan v0.2.3's, bit for bit: pulses of every length, heard whole or through a
// residual high-pass with its tail, from where they sit between the channels; a roll faster than the slots, where the
// pulse nearest its end gives its place; silent presses; a release.
#include <array>
#include <cmath>
#include <cstddef>

#include "grm_hand_pan/core/biquad.hpp"
#include "grm_hand_pan/core/finger_contact.hpp"
#include "grm_hand_pan/core/strike_table.hpp"
#include "kit/butterworth.hpp"
#include "modules/exciters/finger/finger_contacts.hpp"
#include "modules/exciters/finger/finger_tables.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;

// the studio's contacts and the reference's, pressed and stepped alike
class Pair
{
public:
    void press(int velocity, int length, bool filtered, int tail, double left_gain, double right_gain)
    {
        const auto v = static_cast<std::size_t>(velocity);
        contacts_.press(length, &FingerTables::impacts()[v], filtered ? &residual_ : nullptr, tail, left_gain,
                        right_gain);
        reference_.press(length, &grmh::impact_table()[v], filtered ? &reference_residual_ : nullptr, tail,
                         left_gain, right_gain);
    }

    // `count` samples in two channels, every other one through the mono step
    void play(int count, test::Identical& same)
    {
        for (int n = 0; n < count; ++n)
        {
            if (n % 2 == 0)
            {
                same.compare(contacts_.step(), reference_.step());
                continue;
            }
            double left = 0.1, right = -0.2, reference_left = 0.1, reference_right = -0.2;
            same.compare(contacts_.step(left, right), reference_.step(reference_left, reference_right));
            same.compare(left, reference_left);
            same.compare(right, reference_right);
        }
    }

    bool idle_alike() const { return contacts_.idle() == reference_.idle(); }
    bool idle() const { return contacts_.idle(); }

    void release()
    {
        contacts_.release();
        reference_.release();
    }

private:
    BiquadCoefficients residual_ = butterworth::high_pass(1418.0, RATE);
    grmh::BiquadCoefficients reference_residual_ = grmh::high_pass(1418.0, RATE);
    FingerContacts contacts_;
    grmh::FingerContacts reference_;
};

// the samples a MIDI velocity's impact lasts, as a model gives them
int length_of(int velocity)
{
    return static_cast<int>(std::lround(FingerTables::impacts()[static_cast<std::size_t>(velocity)].duration * RATE));
}
} // namespace

int main()
{
    test::TestReport report("reference_finger_contacts");
    static Pair pair; // two banks of pulses, each with its filters: kept off the stack

    test::Identical single, roll, silent;
    bool idle_alike = pair.idle_alike();
    pair.press(64, length_of(64), false, 0, 1.0, 1.0);
    pair.play(1000, single);
    pair.press(127, length_of(127), true, 136, 0.8, 0.6);
    pair.press(1, length_of(1), true, 40, 0.3, 1.0);
    pair.play(2000, single);
    idle_alike = idle_alike && pair.idle_alike();
    report.expect(pair.idle(), "every pulse ends, its tail included");

    // a roll: a press every 3 samples, longer than that, every velocity, filtered and not: the slots run out
    for (int k = 0; k < 120; ++k)
    {
        const int velocity = 1 + (k * 37) % 127;
        pair.press(velocity, length_of(velocity) + k, k % 3 != 0, 20 + k, 0.5 + 0.004 * k, 1.0 - 0.003 * k);
        pair.play(3, roll);
        idle_alike = idle_alike && pair.idle_alike();
    }
    pair.play(3000, roll);
    pair.press(90, length_of(90), true, 50, 1.0, 1.0);
    pair.play(10, roll);
    pair.release();
    pair.play(10, roll);
    idle_alike = idle_alike && pair.idle_alike();

    pair.press(64, 0, true, 10, 1.0, 1.0); // no length
    pair.press(0, 100, false, 0, 1.0, 1.0); // velocity 0: an impact without force
    pair.play(50, silent);
    idle_alike = idle_alike && pair.idle_alike();

    single.expect(report, "pulses heard whole and through their residual, in mono and in two channels");
    roll.expect(report, "a roll faster than the slots, then a release");
    silent.expect(report, "presses without length or force stay silent");
    report.expect(idle_alike, "idle whenever the reference is");
    return report.finish();
}
