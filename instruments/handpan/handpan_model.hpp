// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Everything the networks give for one set of settings: the tone fields, the cavity, and the sound model the audio
// thread plays. Solved on the solver thread, never on the audio thread.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include "constants/acoustics.hpp"
#include "constants/air.hpp"
#include "constants/finger.hpp"
#include "constants/handpan/body.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/handpan/sympathy.hpp"
#include "constants/materials.hpp"
#include "constants/midi.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/mistuning.hpp"
#include "instruments/handpan/stereo_layout.hpp"
#include "instruments/handpan/tone_field_network.hpp"
#include "kit/butterworth.hpp"
#include "kit/note_names.hpp"
#include "models/handpan/calibration.hpp"
#include "models/handpan/settings.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/helmholtz_cavity.hpp"
#include "modules/couplings/coupling_finder.hpp"
#include "modules/exciters/finger/finger_kicks.hpp"
#include "modules/exciters/finger/finger_tables.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/radiation/multipole_radiation.hpp"
#include "modules/resonators/helmholtz_network.hpp"
#include "modules/resonators/modal_mode_design.hpp"

namespace grms::handpan
{
class HandpanModel
{
public:
    // the networks' results for these settings, and the sound model at this sample rate, with what the measurements
    // calibrate (the calibrated instrument: instruments/handpan/handpan_instrument.hpp)
    static HandpanModel solve(const Settings& settings, double sample_rate, const Calibration& calibration)
    {
        if (settings.notes.empty() || settings.notes.size() > static_cast<std::size_t>(MAX_FIELDS))
            throw std::invalid_argument("a handpan has 1 to " + std::to_string(MAX_FIELDS) + " tone fields");
        if (!(sample_rate > 0.0))
            throw std::invalid_argument("the sample rate must be positive");

        HandpanModel model;
        model.cavity_ = solve_helmholtz(vessel(), settings.on_lap ? CAVITY_RESONANCE_ON_LAP
                                                                  : CAVITY_RESONANCE_INTEGRAL_HANG,
                                        settings.temperature);
        for (const int note : settings.notes)
            model.fields_.push_back(ToneFieldNetwork::solve(notes::frequency(note)));
        Mistuning::apply(model.fields_, settings.instrument_seed,
                         calibration.mistuning_spread * std::max(0.0, settings.mistuning_amount));

        SoundModel& sound = model.sound_;
        sound.sample_rate = sample_rate;
        sound.field_count = static_cast<int>(settings.notes.size());
        for (std::size_t i = 0; i < model.fields_.size(); ++i)
            sound.fields[i] = field_sound(settings.notes[i], model.fields_[i], model.cavity_.speed_of_sound,
                                          calibration.participation, sample_rate);
        sound.couplings = find_couplings<static_cast<std::size_t>(MAX_COUPLINGS)>(
            mode_frequencies(model.fields_), calibration.coupling_rate, SYMPATHY_MIN_EXCHANGE, sample_rate);
        sound.cavity = {model.cavity_.frequency.value, model.cavity_.quality_factor.value};
        const double air_density = AirDensity::of(air::STANDARD_PRESSURE, settings.temperature);
        sound.pressure_gain = air_density / (4.0 * std::numbers::pi * LISTENING_DISTANCE) / FULL_SCALE_PRESSURE;
        sound.contact = contact_sound(air_density, sample_rate);
        sound.contact.click_gain *= calibration.participation.click.value;
        StereoLayout::apply(sound, settings.notes, settings.stereo_width);
        return model;
    }

    // the hand pan's vessel, as published (constants/handpan/body.hpp)
    static HelmholtzVessel vessel()
    {
        return {{DING_SHELL_DIAMETER, MEASURED_DIMENSION_SPREAD},
                {HANG_HEIGHT, MEASURED_DIMENSION_SPREAD},
                CAVITY_SHAPE_CONES,
                CAVITY_SHAPE_ELLIPSOIDS,
                acoustics::NECK_RADIATION_FLANGED,
                acoustics::NECK_RADIATION_UNFLANGED};
    }

    // each field's mode frequencies (Hz), the bodies whose modes couple
    static std::vector<std::vector<double>> mode_frequencies(const std::vector<ToneField>& fields)
    {
        std::vector<std::vector<double>> bodies;
        for (const ToneField& field : fields)
        {
            std::vector<double>& body = bodies.emplace_back();
            for (const FieldMode& mode : field.modes)
                body.push_back(mode.frequency.value);
        }
        return bodies;
    }

    const std::vector<ToneField>& fields() const { return fields_; }
    const HelmholtzCavity& cavity() const { return cavity_; }
    const SoundModel& sound() const { return sound_; }
    SoundModel& sound() { return sound_; }

private:
    // the finger on the steel: each MIDI velocity's impact (modules/exciters/finger/pulp_impact.hpp), and the
    // pressure a force on the sheet radiates. Newton: the volume the sheet sweeps accelerates by F / rho_s whatever
    // shape it vibrates in; at the click's wavelengths (above the modes, 11 cm and shorter) the 50 cm shell is a
    // baffle: p = rho0 F / (2 pi r rho_s) [KF00]. Each field hears it through its residual (FieldSound::click_residual).
    static ContactSound contact_sound(double air_density, double sample_rate)
    {
        ContactSound contact;
        contact.impacts = &FingerTables::impacts();
        for (std::size_t velocity = 1; velocity < contact.length.size(); ++velocity)
            contact.length[velocity] =
                std::max(1, static_cast<int>(std::lround((*contact.impacts)[velocity].duration * sample_rate)));
        const double surface_density = materials::STEEL_DENSITY.value * SHELL_THICKNESS.value;
        contact.click_gain = air_density / (2.0 * std::numbers::pi * LISTENING_DISTANCE * surface_density) /
                             FULL_SCALE_PRESSURE;
        return contact;
    }

    // a field ready to play: each mode's rotation per sample, the air it moves (the field's area times its radiation
    // factor), the decay a resting finger adds, and the velocity each MIDI velocity's strike gives it
    static FieldSound field_sound(int note, const ToneField& field, double speed_of_sound,
                                  const Participation& participation, double sample_rate)
    {
        FieldSound sound;
        sound.note = note;
        const double radius = field.effective_radius.value;
        sound.area = std::numbers::pi * radius * radius;
        // the finger's click above the modes: a high-pass at the highest mode, ringing out over a few of its periods
        double highest = 0.0;
        for (const FieldMode& m : field.modes)
            highest = std::max(highest, m.frequency.value);
        sound.click_residual = butterworth::high_pass(highest, sample_rate);
        sound.click_tail = static_cast<int>(std::ceil(CLICK_TAIL_PERIODS * sample_rate / highest));
        const double mass = materials::STEEL_DENSITY.value * SHELL_THICKNESS.value * sound.area;
        const double pulp_hardening =
            FingerTables::strikes()[static_cast<std::size_t>(finger::MIDI_VELOCITY_REFERENCE)].pulp_hardening.value;
        for (std::size_t m = 0; m < field.modes.size(); ++m)
        {
            const FieldMode& measured = field.modes[m];
            ModalMode& mode = sound.modes[m];
            mode = design_modal_mode(measured.frequency.value, measured.t60.value, sample_rate);
            mode.radiating_area =
                sound.area * radiation::multipole_factor(measured.multipole_order,
                                                         mode.angular_frequency / speed_of_sound, radius);
            sound.modal_mass[m] = mass * FieldShapes::mass_shares()[m];
            sound.rest_decay[m] = RestingFinger::antinode_decay(mode.angular_frequency, mass,
                                                                FieldShapes::mass_shares()[m], pulp_hardening);
            sound.kicks[m] = FingerKicks::of_mode(participation.of_mode(m), measured.frequency.value, mass);
        }
        return sound;
    }

    std::vector<ToneField> fields_;
    HelmholtzCavity cavity_{};
    SoundModel sound_;
};
} // namespace grms::handpan
