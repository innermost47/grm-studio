// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The real-time hand pan: a modal bank per field, the Helmholtz air of the cavity, the fingers on the steel, the
// pressure that reaches the listener. It reads a SoundModel and never allocates, locks or solves a network. It plays
// timed touches in one channel or two (grms::OfflineEngine): the offline renderer and the host drive it alike.
#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

#include "constants/handpan/sound.hpp"
#include "constants/midi.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/strike_placement.hpp"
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
    // renders `channel_count` channels: 1 the pressure as one hears it, 2 each field from where it sits
    explicit HandpanEngine(int channel_count = 2) : channel_count_(channel_count)
    {
        if (channel_count != 1 && channel_count != 2)
            throw std::invalid_argument("the hand pan renders one channel or two");
    }

    // plays `sound` from now on (a model from the mailbox); the fields keep ringing
    void set_model(const SoundModel* sound)
    {
        sound_ = sound;
        if (sound_ != nullptr)
            cavity_.set(sound_->cavity.frequency, sound_->cavity.quality_factor, sound_->sample_rate);
    }

    // a finger strikes the field tuned to `note`, at a MIDI velocity, at a place of it ('D' by default); a note no
    // field is tuned to is silent
    void strike(int note, int midi_velocity, FieldPoint point = {})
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
                            &struck.click_residual, struck.click_tail, struck.left_gain, struck.right_gain);
    }

    // what a finger does to the field tuned to `note`: strikes it (at a MIDI velocity), lays itself at `point` and
    // damps it until lifted, or lifts what lay there
    void play(int note, int midi_velocity, TouchKind kind, FieldPoint point)
    {
        if (kind == TouchKind::strike)
        {
            strike(note, midi_velocity, point);
            return;
        }
        if (sound_ == nullptr)
            return;
        const int field = sound_->field_of(note);
        if (field < 0)
            return;
        ModalBank<FIELD_MODE_COUNT>& bank = banks_[static_cast<std::size_t>(field)];
        if (kind == TouchKind::rest)
            bank.damp(RestingFinger::keep_per_sample(sound_->fields[static_cast<std::size_t>(field)].rest_decay,
                                                     FieldShapes::at(point), sound_->sample_rate));
        else
            bank.release();
    }

    // grms::OfflineEngine: a timed touch
    void handle(const TimedTouch& touch) { play(touch.note, touch.velocity, touch.kind, touch.point); }

    // grms::OfflineEngine: `count` samples in the engine's channels
    void render(float* const* channels, int count)
    {
        if (channel_count_ == 1)
            render(channels[0], count);
        else
            render_stereo(channels[0], channels[1], count);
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

    int channel_count() const { return channel_count_; }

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
    Pressure step()
    {
        Pressure p;
        if (sound_ == nullptr)
            return p;
        double breathing = 0.0; // m3/s: the fundamentals change the cavity's volume
        for (int i = 0; i < sound_->field_count; ++i)
        {
            const auto f = static_cast<std::size_t>(i);
            const FieldSound& field = sound_->fields[f];
            const double field_pressure = sound_->pressure_gain * banks_[f].step(field.modes);
            p.mono += field_pressure;
            p.left += field.left_gain * field_pressure;
            p.right += field.right_gain * field_pressure;
            breathing += field.area * banks_[f].velocity(0);
        }
        const double gu = sound_->pressure_gain * cavity_.step(breathing);
        double click_left = 0.0, click_right = 0.0;
        const double click = contacts_.step(click_left, click_right);
        p.mono += gu + sound_->contact.click_gain * click;
        p.left += gu + sound_->contact.click_gain * click_left;
        p.right += gu + sound_->contact.click_gain * click_right;
        exchange();
        return p;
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

    int channel_count_;
    const SoundModel* sound_ = nullptr;
    std::array<ModalBank<FIELD_MODE_COUNT>, static_cast<std::size_t>(MAX_FIELDS)> banks_{};
    HelmholtzResonator cavity_;
    FingerContacts contacts_;
};
} // namespace grms::handpan
