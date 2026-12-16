// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/audio/studio_audio.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <utility>

#include "app/audio/audio_thread_priority.hpp"
#include "constants/midi.hpp"
#include "kit/keyboard_wheels.hpp"
#include "models/gesture.hpp"

namespace grms::ui
{
namespace
{
// the MIDI input's queue of the audio graph (session/audio_graph.hpp), the interface's being 0
constexpr std::size_t MIDI_PRODUCER = 1;
constexpr int OUTPUTS = 2;
} // namespace

StudioAudio::StudioAudio(StudioSetup setup, bool with_device) : with_device_(with_device), setup_(std::move(setup))
{
    if (!with_device_)
        return;
    devices_.initialiseWithDefaultDevices(0, OUTPUTS);
    for (const juce::MidiDeviceInfo& input : juce::MidiInput::getAvailableDevices())
        devices_.setMidiInputDeviceEnabled(input.identifier, true);
    devices_.addMidiInputDeviceCallback({}, this);
    devices_.addAudioCallback(this);
}

StudioAudio::~StudioAudio()
{
    if (with_device_)
    {
        devices_.removeAudioCallback(this);
        devices_.removeMidiInputDeviceCallback({}, this);
    }
    if (opener_.joinable())
        opener_.join();
    cancelPendingUpdate();
}

juce::String StudioAudio::status() const
{
    if (opening_)
        return "Opening the room: the head, the machine measured, the instruments solved...";
    return error_;
}

void StudioAudio::play(std::size_t instrument, int note, int velocity)
{
    if (session_ != nullptr)
        session_->play({instrument, 0, note, velocity});
}

std::array<float, 2> StudioAudio::ear_peaks() { return {ears_[0].exchange(0.0f), ears_[1].exchange(0.0f)}; }

float StudioAudio::load() { return load_.exchange(0.0f); }

std::uint64_t StudioAudio::xruns() const
{
    return late_.load(std::memory_order_relaxed) + skipped_.load(std::memory_order_relaxed);
}

int StudioAudio::device_xruns() const
{
    if (juce::AudioIODevice* device = with_device_ ? devices_.getCurrentAudioDevice() : nullptr)
        return device->getXRunCount();
    return -1;
}

void StudioAudio::keep_max(std::atomic<float>& kept, float value)
{
    float current = kept.load(std::memory_order_relaxed);
    while (value > current && !kept.compare_exchange_weak(current, value, std::memory_order_relaxed))
    {
    }
}

void StudioAudio::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    const double rate = device->getCurrentSampleRate();
    const int block = device->getCurrentBufferSizeSamples();
    juce::MessageManager::callAsync([this, rate, block] { open_for(rate, block); });
}

void StudioAudio::open_for(double sample_rate, int block)
{
    if (opening_ || (!requested_ && session_ != nullptr && session_->setup().sample_rate == sample_rate &&
                     session_->setup().block == block))
        return;
    if (opener_.joinable())
        opener_.join();
    if (requested_) // the project asked for
    {
        setup_.project = std::move(*requested_);
        requested_.reset();
    }
    else if (session_ != nullptr) // the room, the instruments, their parts and the piece as they are now
        setup_ = session_->setup();
    setup_.sample_rate = sample_rate;
    setup_.block = block;
    opening_ = true;
    error_.clear();
    opener_ = std::thread([this, setup = setup_, raise = helper_priority()] {
        std::unique_ptr<StudioSession> made;
        juce::String error;
        try
        {
            made = std::make_unique<StudioSession>(GRMS_SADIE2_DIR, setup, raise);
        }
        catch (const std::exception& e)
        {
            error = juce::String("The room could not open: ") + e.what() + " (" +
                    juce::String(setup.sample_rate / 1000.0, 1) + " kHz; the heads are measured at 44.1, 48 and 96)";
        }
        {
            const std::lock_guard guard(opened_lock_);
            opened_ = std::move(made);
            opened_error_ = error;
        }
        triggerAsyncUpdate();
    });
}

std::function<void()> StudioAudio::helper_priority() const
{
    juce::AudioIODevice* device = with_device_ ? devices_.getCurrentAudioDevice() : nullptr;
    if (device == nullptr)
        return {};
    const double period_ms = 1000.0 * device->getCurrentBufferSizeSamples() / device->getCurrentSampleRate();
    return [workgroup = device->getWorkgroup(), period_ms] { AudioThreadPriority::raise(workgroup, period_ms); };
}

void StudioAudio::handleAsyncUpdate()
{
    std::unique_ptr<StudioSession> made;
    {
        const std::lock_guard guard(opened_lock_);
        made = std::move(opened_);
        error_ = opened_error_;
    }
    opening_ = false;
    install(std::move(made));
    // the device changed while this session opened
    if (juce::AudioIODevice* device = devices_.getCurrentAudioDevice())
        open_for(device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples());
}

void StudioAudio::install(std::unique_ptr<StudioSession> made)
{
    if (made != nullptr)
    {
        const juce::SpinLock::ScopedLockType audio(lock_);
        const juce::SpinLock::ScopedLockType midi(midi_lock_);
        std::swap(session_, made);
        late_.store(0, std::memory_order_relaxed);
        skipped_.store(0, std::memory_order_relaxed);
    }
    made.reset(); // the old session, once the audio thread has let it go
    if (on_session)
        on_session();
}

void StudioAudio::open_project(const StudioProject& project)
{
    if (!with_device_)
    {
        setup_.project = project;
        if (session_ != nullptr)
            open_now(session_->setup().sample_rate, session_->setup().block);
        return;
    }
    requested_ = project;
    // opened now with the device, else when it starts (audioDeviceAboutToStart), or once the session opening is in
    if (juce::AudioIODevice* device = devices_.getCurrentAudioDevice())
        open_for(device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples());
}

void StudioAudio::open_now(double sample_rate, int block)
{
    setup_.sample_rate = sample_rate;
    setup_.block = block;
    install(std::make_unique<StudioSession>(GRMS_SADIE2_DIR, setup_));
}

void StudioAudio::audioDeviceIOCallbackWithContext(const float* const*, int, float* const* outputs, int output_count,
                                                   int samples, const juce::AudioIODeviceCallbackContext&)
{
    process(outputs, output_count, samples);
}

void StudioAudio::process(float* const* outputs, int output_count, int samples)
{
    const auto start = std::chrono::steady_clock::now();
    for (int c = 0; c < output_count; ++c)
        if (outputs[c] != nullptr)
            std::fill_n(outputs[c], samples, 0.0f);
    double rate = 0.0;
    {
        const juce::SpinLock::ScopedTryLockType playing(lock_);
        if (!playing.isLocked())
            skipped_.fetch_add(1, std::memory_order_relaxed);
        else if (session_ != nullptr && output_count >= OUTPUTS && outputs[0] != nullptr && outputs[1] != nullptr)
        {
            session_->graph().process(outputs[0], outputs[1], samples);
            rate = session_->setup().sample_rate;
        }
    }
    for (int c = 0; c < std::min(output_count, OUTPUTS); ++c)
        if (outputs[c] != nullptr)
        {
            float peak = 0.0f;
            for (int n = 0; n < samples; ++n)
                peak = std::max(peak, std::fabs(outputs[c][n]));
            keep_max(ears_[static_cast<std::size_t>(c)], peak);
        }
    if (rate > 0.0 && samples > 0)
    {
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        const double share = took * rate / samples;
        keep_max(load_, static_cast<float>(share));
        if (share > 1.0)
            late_.fetch_add(1, std::memory_order_relaxed);
    }
}

void StudioAudio::audioDeviceStopped() {}

void StudioAudio::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    // a key struck strikes, held until let go, with the wheels where they are; a wheel turned moves the fingers held.
    // The keyboard is the first player's: each note on whichever of their hand pans has it
    const juce::SpinLock::ScopedLockType reading(midi_lock_);
    Gesture gesture{};
    gesture.instrument = ANY_INSTRUMENT;
    if (message.isNoteOn() || message.isNoteOff())
    {
        gesture.note = message.getNoteNumber();
        gesture.velocity = message.getVelocity();
    }
    if (message.isNoteOn())
        gesture.held = true;
    else if (message.isNoteOff())
        gesture.kind = TouchKind::lift;
    else if (message.isPitchWheel())
    {
        bend_ = KeyboardWheels::bend(message.getPitchWheelValue());
        gesture.kind = TouchKind::move;
    }
    else if (message.isControllerOfType(midi::MODULATION_WHEEL))
    {
        press_ = KeyboardWheels::press(message.getControllerValue());
        gesture.kind = TouchKind::move;
    }
    else
        return;
    gesture.bend = bend_;
    gesture.press = press_;
    if (session_ != nullptr)
        session_->play(gesture, MIDI_PRODUCER);
}
} // namespace grms::ui
