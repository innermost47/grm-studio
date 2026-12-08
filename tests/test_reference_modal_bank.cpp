// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The modal bank is GRM Hand Pan v0.2.3's field voice, bit for bit. The modes it is given (designed from each field's
// frequencies and T60, their radiating area from the multipole module) are the reference's; then each instrument is
// played as the reference's engine plays its fields: struck at 'D' while silent, at 'O' and 'P' while ringing, a
// finger laid and lifted, a field silenced, the coupled modes exchanging their energy at every sample. Three complete
// models (seconds each): every sample rate, the widest scale (D Hijaz, up to D5), free and on the lap.
#include <array>
#include <cstddef>
#include <numbers>
#include <tuple>
#include <utility>
#include <vector>

#include "grm_hand_pan/core/resting_finger.hpp"
#include "grm_hand_pan/core/voice.hpp"
#include "modules/radiation/multipole_radiation.hpp"
#include "modules/resonators/modal_bank.hpp"
#include "modules/resonators/modal_mode_design.hpp"
#include "support/identical.hpp"
#include "support/reference_models.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr std::size_t MODES = grmh::FIELD_MODES;
using Bank = ModalBank<MODES>;
using Modes = std::array<ModalMode, MODES>;

// a field's area and its modes, as the studio designs them
struct DesignedField
{
    double area = 0.0;
    Modes modes{};
};

DesignedField design(const grmh::ToneField& field, double speed_of_sound, double sample_rate)
{
    DesignedField designed;
    const double radius = field.effective_radius.value;
    designed.area = std::numbers::pi * radius * radius;
    for (std::size_t m = 0; m < MODES; ++m)
    {
        const grmh::Mode& measured = field.modes[m];
        ModalMode& mode = designed.modes[m];
        mode = design_modal_mode(measured.frequency.value, measured.t60.value, sample_rate);
        mode.radiating_area =
            designed.area * radiation::multipole_factor(measured.multipole_order,
                                                        mode.angular_frequency / speed_of_sound, radius);
    }
    return designed;
}

void compare(test::Identical& same, const DesignedField& studio, const grmh::FieldSound& reference)
{
    same.compare(studio.area, reference.area);
    for (std::size_t m = 0; m < MODES; ++m)
    {
        same.compare(studio.modes[m].rotation_re, reference.modes[m].rotation_re);
        same.compare(studio.modes[m].rotation_im, reference.modes[m].rotation_im);
        same.compare(studio.modes[m].angular_frequency, reference.modes[m].angular_frequency);
        same.compare(studio.modes[m].decay_rate, reference.modes[m].decay_rate);
        same.compare(studio.modes[m].radiating_area, reference.modes[m].radiating_area);
    }
}

// every field of one instrument, in the studio's banks and in the reference's voices
class Pair
{
public:
    Pair(const grmh::SoundModel& sound, std::vector<DesignedField> designed)
        : sound_(sound), designed_(std::move(designed)), banks_(designed_.size()), voices_(designed_.size())
    {
        for (std::size_t i = 0; i < voices_.size(); ++i)
            voices_[i].set_sound(&sound_.fields[i]);
    }

    std::size_t size() const { return banks_.size(); }

    void strike(std::size_t field, int velocity, grmh::FieldPoint point)
    {
        for (std::size_t m = 0; m < MODES; ++m)
            banks_[field].kick(m, sound_.fields[field].modes[m].strike_velocity[static_cast<std::size_t>(velocity)] *
                                      grmh::StrikePlacement::mode_gain(m, point));
        voices_[field].strike(velocity, point);
    }

    void rest(std::size_t field, grmh::FieldPoint point)
    {
        const auto keep = grmh::RestingFinger::keep_per_sample(sound_.fields[field], point, sound_.sample_rate);
        banks_[field].damp(keep);
        voices_[field].rest(keep);
    }

    void lift(std::size_t field)
    {
        banks_[field].release();
        voices_[field].lift();
    }

    void silence(std::size_t field)
    {
        banks_[field].silence();
        voices_[field].silence();
    }

    // one sample of every field, then the exchanges of the coupled modes, as the reference's engine runs them
    void step(test::Identical& motion)
    {
        for (std::size_t i = 0; i < size(); ++i)
        {
            const grmh::FieldMotion reference = voices_[i].step();
            motion.compare(banks_[i].step(designed_[i].modes), reference.volume_acceleration);
            motion.compare(designed_[i].area * banks_[i].velocity(0), reference.breathing);
        }
        for (int c = 0; c < sound_.coupling_count; ++c)
        {
            const grmh::Coupling& k = sound_.couplings[static_cast<std::size_t>(c)];
            const auto a = static_cast<std::size_t>(k.field_a), b = static_cast<std::size_t>(k.field_b);
            const auto m = static_cast<std::size_t>(k.mode_a), n = static_cast<std::size_t>(k.mode_b);
            Bank::exchange(banks_[a], m, banks_[b], n, k.cos_angle, k.sin_angle);
            grmh::FieldVoice::exchange(voices_[a], m, voices_[b], n, k.cos_angle, k.sin_angle);
        }
    }

    void compare_amplitudes(test::Identical& same) const
    {
        for (std::size_t i = 0; i < size(); ++i)
            for (std::size_t m = 0; m < MODES; ++m)
                same.compare(banks_[i].amplitude(m), voices_[i].amplitude(m));
    }

private:
    const grmh::SoundModel& sound_;
    std::vector<DesignedField> designed_;
    std::vector<Bank> banks_;
    std::vector<grmh::FieldVoice> voices_;
};
} // namespace

int main()
{
    test::TestReport report("reference_modal_bank");
    const grmh::FieldPoint d{}, o = grmh::FieldShapes::octave_antinode(), p = grmh::FieldShapes::fifth_antinode();

    static_assert(test::SAMPLE_RATES.size() == 3, "one model per sample rate");
    const std::array<std::tuple<const char*, bool, double>, 3> cases{{{"D Kurd", false, test::SAMPLE_RATES[0]},
                                                                       {"D Hijaz", false, test::SAMPLE_RATES[1]},
                                                                       {"D Kurd", true, test::SAMPLE_RATES[2]}}};

    test::Identical modes, motion, amplitudes;
    for (const auto& [scale, on_lap, rate] : cases)
    {
        const grmh::Model model = test::reference_model(scale, on_lap, rate);
        std::vector<DesignedField> designed;
        for (std::size_t i = 0; i < model.fields().size(); ++i)
        {
            designed.push_back(design(model.fields()[i], model.cavity().speed_of_sound, rate));
            compare(modes, designed.back(), model.sound().fields[i]);
        }

        Pair pair(model.sound(), designed);
        const auto segment = static_cast<int>(0.1 * rate);
        const auto play = [&] {
            for (int n = 0; n < segment; ++n)
                pair.step(motion);
        };
        for (std::size_t i = 0; i < pair.size(); ++i)
            pair.strike(i, 40 + 9 * static_cast<int>(i), d);
        play();
        pair.strike(0, 127, o);
        pair.strike(1, 90, p);
        play();
        pair.rest(0, o);
        pair.rest(2, d);
        play();
        pair.lift(0);
        pair.silence(1);
        pair.strike(3, 1, p);
        play();
        pair.compare_amplitudes(amplitudes);
    }
    modes.expect(report, "each field's area and modes, designed from its frequencies and T60");
    motion.expect(report, "every field's volume acceleration and breathing, at every sample");
    amplitudes.expect(report, "every mode's amplitude at the end");
    return report.finish();
}
