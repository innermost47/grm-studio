// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's hand pan against GRM Hand Pan v0.2.3: the same settings for both, and every number of their models
// compared bit for bit.
#pragma once

#include <cstddef>

#include "grm_hand_pan/core/model.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "support/identical.hpp"

namespace grms::test
{
inline grmh::Settings reference_settings_of(const handpan::Settings& s)
{
    grmh::Settings r;
    r.notes = s.notes;
    r.on_lap = s.on_lap;
    r.temperature = s.temperature;
    r.instrument_seed = s.instrument_seed;
    r.stereo_width = s.stereo_width;
    r.mistuning_amount = s.mistuning_amount;
    return r;
}

inline void compare(Identical& same, const Measured& studio, const grmh::Measured& reference)
{
    same.compare(studio.value, reference.value);
    same.compare(studio.spread, reference.spread);
}

inline void compare_field(Identical& same, const handpan::ToneField& s, const grmh::ToneField& r)
{
    same.compare(s.fundamental, r.fundamental);
    compare(same, s.effective_radius, r.effective_radius);
    same.compare(static_cast<int>(s.modes.size()), static_cast<int>(r.modes.size()));
    for (std::size_t m = 0; m < s.modes.size() && m < r.modes.size(); ++m)
    {
        compare(same, s.modes[m].frequency, r.modes[m].frequency);
        compare(same, s.modes[m].t60, r.modes[m].t60);
        same.compare(s.modes[m].multipole_order, r.modes[m].multipole_order);
    }
}

inline void compare_fields(Identical& same, const handpan::HandpanModel& studio, const grmh::Model& reference)
{
    same.compare(static_cast<int>(studio.fields().size()), static_cast<int>(reference.fields().size()));
    for (std::size_t i = 0; i < studio.fields().size() && i < reference.fields().size(); ++i)
        compare_field(same, studio.fields()[i], reference.fields()[i]);
    const HelmholtzCavity& c = studio.cavity();
    const grmh::Cavity& rc = reference.cavity();
    compare(same, c.frequency, rc.frequency);
    compare(same, c.t60, rc.t60);
    compare(same, c.quality_factor, rc.quality_factor);
    compare(same, c.volume, rc.volume);
    compare(same, c.neck_conductance, rc.neck_conductance);
    same.compare(c.speed_of_sound, rc.speed_of_sound);
}

inline void compare_sound(Identical& same, const handpan::SoundModel& s, const grmh::SoundModel& r)
{
    same.compare(s.sample_rate, r.sample_rate);
    same.compare(s.field_count, r.field_count);
    for (std::size_t i = 0; i < s.fields.size(); ++i)
    {
        const handpan::FieldSound& f = s.fields[i];
        const grmh::FieldSound& rf = r.fields[i];
        same.compare(f.note, rf.note);
        same.compare(f.area, rf.area);
        for (std::size_t m = 0; m < f.modes.size(); ++m)
        {
            same.compare(f.modes[m].rotation_re, rf.modes[m].rotation_re);
            same.compare(f.modes[m].rotation_im, rf.modes[m].rotation_im);
            same.compare(f.modes[m].angular_frequency, rf.modes[m].angular_frequency);
            same.compare(f.modes[m].decay_rate, rf.modes[m].decay_rate);
            same.compare(f.modes[m].radiating_area, rf.modes[m].radiating_area);
            for (std::size_t v = 0; v < f.kicks[m].size(); ++v)
                same.compare(f.kicks[m][v], rf.modes[m].strike_velocity[v]);
            same.compare(f.rest_decay[m], rf.rest_decay[m]);
        }
        same.compare(f.click_residual.b0, rf.click_residual.b0);
        same.compare(f.click_residual.b1, rf.click_residual.b1);
        same.compare(f.click_residual.b2, rf.click_residual.b2);
        same.compare(f.click_residual.a1, rf.click_residual.a1);
        same.compare(f.click_residual.a2, rf.click_residual.a2);
        same.compare(f.click_tail, rf.click_tail);
        same.compare(f.left_gain, rf.left_gain);
        same.compare(f.right_gain, rf.right_gain);
    }
    same.compare(s.cavity.frequency, r.cavity.frequency);
    same.compare(s.cavity.quality_factor, r.cavity.quality_factor);
    for (std::size_t v = 0; v < s.contact.length.size(); ++v)
        same.compare(s.contact.length[v], r.contact.length[v]);
    same.compare(s.contact.impacts != nullptr, r.contact.impacts != nullptr);
    same.compare(s.contact.click_gain, r.contact.click_gain);
    same.compare(s.couplings.count, r.coupling_count);
    for (std::size_t i = 0; i < s.couplings.pairs.size(); ++i)
    {
        const ModeCoupling& c = s.couplings.pairs[i];
        const grmh::Coupling& rc = r.couplings[i];
        same.compare(c.body_a, rc.field_a);
        same.compare(c.mode_a, rc.mode_a);
        same.compare(c.body_b, rc.field_b);
        same.compare(c.mode_b, rc.mode_b);
        same.compare(c.cos_angle, rc.cos_angle);
        same.compare(c.sin_angle, rc.sin_angle);
    }
    same.compare(s.pressure_gain, r.pressure_gain);
}
} // namespace grms::test
