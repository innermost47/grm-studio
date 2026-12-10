// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The real-time hand pan: a modal bank per field, the Helmholtz air of the cavity, the fingers on the steel, the
// pressure that reaches the listener. It reads a SoundModel and never allocates, locks or solves a network. It plays
// timed touches (grms::OfflineEngine) in one channel, two, or one output per point it radiates from (each field and its
// clicks, then the Gu), which the scene places in the room: the offline renderer and the host drive it alike.
#pragma once

#include <array>
#include <complex>
#include <cstddef>

#include "constants/finger.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/midi.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/strike_placement.hpp"
#include "models/handpan/engine_output.hpp"
#include "models/handpan/pressure.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/handpan/timed_touch.hpp"
#include "modules/exciters/finger/finger_contacts.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "modules/resonators/helmholtz_resonator.hpp"
#include "modules/resonators/modal_bank.hpp"

namespace grms::handpan
{
class HandpanEngine
{
public:
    explicit HandpanEngine(EngineOutput output = EngineOutput::stereo) : output_(output) {}

    // plays `sound` from now on (a model from the mailbox); the fields keep ringing
    void set_model(const SoundModel* sound)
    {
        sound_ = sound;
        if (sound_ != nullptr)
            cavity_.set(sound_->cavity.frequency, sound_->cavity.quality_factor, sound_->sample_rate);
    }

    // a finger strikes the field tuned to `note`, at a MIDI velocity, at a place of it ('D' by default); a note no
    // field is tuned to is silent
    void strike(int note, int midi_velocity, TouchPoint point = {})
    {
        if (sound_ == nullptr)
            return;
        const int field = sound_->field_of(note);
        if (field < 0 || midi_velocity <= 0 || midi_velocity >= midi::VELOCITIES)
            return;
        const FieldSound& struck = sound_->fields[static_cast<std::size_t>(field)];
        const auto velocity = static_cast<std::size_t>(midi_velocity);
        ModalBank<FIELD_MODE_COUNT>& bank = banks_[static_cast<std::size_t>(field)];
        for (std::size_t m = 0; m < FIELD_MODE_COUNT; ++m)
            bank.kick(m, struck.kicks[m][velocity] * StrikePlacement::mode_gain(m, point));
        if (sound_->contact.impacts != nullptr)
            contacts_.press(sound_->contact.length[velocity], &(*sound_->contact.impacts)[velocity],
                            &struck.click_residual, struck.click_tail, struck.left_gain, struck.right_gain, field);
    }

    // a finger lays itself at `point` of the field tuned to `note`, pressing `force` (N), and damps it until lifted;
    // laid again, it has slid there (one finger on a field)
    void lay(int note, TouchPoint point, double force = finger::REST_FORCE)
    {
        if (sound_ == nullptr)
            return;
        const int field = sound_->field_of(note);
        if (field < 0)
            return;
        banks_[static_cast<std::size_t>(field)].damp(RestingFinger::keep_per_sample(
            sound_->fields[static_cast<std::size_t>(field)].rest_decay, FieldShapes::at(point), sound_->sample_rate,
            force));
    }

    // the finger on the field tuned to `note` lifts
    void lift(int note)
    {
        if (sound_ == nullptr)
            return;
        const int field = sound_->field_of(note);
        if (field >= 0)
            banks_[static_cast<std::size_t>(field)].release();
    }

    // what a finger does to the field tuned to `note`: strikes it (at a MIDI velocity), lays itself at `point` (the
    // lightest finger) and damps it until lifted, or lifts what lay there; the expression is the player's
    void play(int note, int midi_velocity, TouchKind kind, TouchPoint point)
    {
        if (kind == TouchKind::strike)
            strike(note, midi_velocity, point);
        else if (kind == TouchKind::rest)
            lay(note, point);
        else if (kind == TouchKind::lift)
            lift(note);
    }

    // grms::OfflineEngine: a timed touch
    void handle(const TimedTouch& touch) { play(touch.note, touch.velocity, touch.kind, touch.point); }

    // grms::OfflineEngine: `count` samples in the engine's channels (channel_count())
    void render(float* const* channels, int count)
    {
        if (output_ == EngineOutput::mono)
            render(channels[0], count);
        else if (output_ == EngineOutput::stereo)
            render_stereo(channels[0], channels[1], count);
        else
            render_points(channels, count);
    }

    // the pressure at the listener, in full scale, for `count` samples: the modes' p = rho / (4 pi r) dU/dt, dU/dt the
    // volume acceleration of the fields out of the shell and of the Gu's plug, and the fingers' click
    void render(float* out, int count)
    {
        for (int n = 0; n < count; ++n)
            out[n] = static_cast<float>(step().mono);
    }

    // the same in two channels: each field and its click from where it sits, the Gu in the middle
    void render_stereo(float* left, float* right, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            const Pressure p = step();
            left[n] = static_cast<float>(p.left);
            right[n] = static_cast<float>(p.right);
        }
    }

    // the same, from where it comes: `points[f]` each field f and its fingers' clicks, `points[field_count]` the Gu
    void render_points(float* const* points, int count)
    {
        if (sound_ == nullptr)
            return;
        const auto gu_point = static_cast<std::size_t>(sound_->field_count);
        const double click_gain = sound_->contact.click_gain;
        for (int n = 0; n < count; ++n)
        {
            std::array<double, static_cast<std::size_t>(MAX_FIELDS)> field{}, click{};
            const double gu = step_fields([&](std::size_t f, double pressure) { field[f] = pressure; });
            contacts_.step(click);
            for (std::size_t f = 0; f < gu_point; ++f)
                points[f][n] = static_cast<float>(field[f] + click_gain * click[f]);
            points[gu_point][n] = static_cast<float>(gu);
        }
    }

    // the channels render() fills: 1, 2, or the model's fields and the Gu (none before a model)
    int channel_count() const
    {
        if (output_ == EngineOutput::points)
            return sound_ != nullptr ? sound_->field_count + 1 : 0;
        return output_ == EngineOutput::mono ? 1 : 2;
    }

    EngineOutput output() const { return output_; }

    // a mode's complex velocity, and a change of it (the room's air driving it, session/sympathy/air_sympathy.hpp)
    std::complex<double> state(int field, int mode) const
    {
        return banks_[static_cast<std::size_t>(field)].state(static_cast<std::size_t>(mode));
    }
    void add(int field, int mode, std::complex<double> change)
    {
        banks_[static_cast<std::size_t>(field)].add(static_cast<std::size_t>(mode), change);
    }

    // a mode's amplitude (m/s), for views and tests
    double amplitude(int field, int mode) const
    {
        return banks_[static_cast<std::size_t>(field)].amplitude(static_cast<std::size_t>(mode));
    }

    // every finger laid is lifted (the song stopped: the hands leave the instrument)
    void lift_all()
    {
        for (auto& bank : banks_)
            bank.release();
    }

    void silence()
    {
        for (auto& bank : banks_)
            bank.silence();
        cavity_.silence();
        contacts_.release();
    }

private:
    // one sample heard as one and in two channels
    Pressure step()
    {
        Pressure p;
        if (sound_ == nullptr)
            return p;
        const double gu = step_fields([&](std::size_t f, double pressure) {
            const FieldSound& field = sound_->fields[f];
            p.mono += pressure;
            p.left += field.left_gain * pressure;
            p.right += field.right_gain * pressure;
        });
        double click_left = 0.0, click_right = 0.0;
        const double click = contacts_.step(click_left, click_right);
        p.mono += gu + sound_->contact.click_gain * click;
        p.left += gu + sound_->contact.click_gain * click_left;
        p.right += gu + sound_->contact.click_gain * click_right;
        return p;
    }

    // the fields and the cavity one sample on: `heard(f, pressure)` told each field's pressure in turn, the Gu's
    // returned; then the fields exchange their energy (the fingers' clicks are the caller's: they touch neither)
    template <class Heard>
    double step_fields(const Heard& heard)
    {
        double breathing = 0.0; // m3/s: the fundamentals change the cavity's volume
        for (int i = 0; i < sound_->field_count; ++i)
        {
            const auto f = static_cast<std::size_t>(i);
            const FieldSound& field = sound_->fields[f];
            heard(f, sound_->pressure_gain * banks_[f].step(field.modes));
            breathing += field.area * banks_[f].velocity(0);
        }
        const double gu = sound_->pressure_gain * cavity_.step(breathing);
        exchange();
        return gu;
    }

    // the fields sing together: each coupled pair of modes exchanges its energy over one sample
    void exchange()
    {
        for (int i = 0; i < sound_->couplings.count; ++i)
        {
            const ModeCoupling& c = sound_->couplings.pairs[static_cast<std::size_t>(i)];
            ModalBank<FIELD_MODE_COUNT>::exchange(
                banks_[static_cast<std::size_t>(c.body_a)], static_cast<std::size_t>(c.mode_a),
                banks_[static_cast<std::size_t>(c.body_b)], static_cast<std::size_t>(c.mode_b), c.cos_angle,
                c.sin_angle);
        }
    }

    EngineOutput output_;
    const SoundModel* sound_ = nullptr;
    std::array<ModalBank<FIELD_MODE_COUNT>, static_cast<std::size_t>(MAX_FIELDS)> banks_{};
    HelmholtzResonator cavity_;
    FingerContacts contacts_;
};
} // namespace grms::handpan
