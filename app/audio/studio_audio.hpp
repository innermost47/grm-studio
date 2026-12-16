// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio on the sound card: the device and the MIDI inputs (JUCE), and the session they play
// (session/studio_session.hpp). A session opens off the message thread, at the device's rate and block, and opens
// again when the device changes; until it is ready the card plays silence. The audio thread never waits: it plays the
// session only when it can take it at once. What the interface shows is read here: the levels at the ears, the share
// of each callback's time the room took, the loudest each instrument radiated, and the callbacks that failed the card
// (late: they took longer than the sound they gave; skipped: the session was being swapped).
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>

#include "models/studio_setup.hpp"
#include "session/studio_session.hpp"

namespace grms::ui
{
class StudioAudio : private juce::AudioIODeviceCallback,
                    private juce::MidiInputCallback,
                    private juce::AsyncUpdater
{
public:
    // opens the default output and every MIDI input (none without `with_device`: a tool drives it); `setup`'s rate
    // and block become the device's
    explicit StudioAudio(StudioSetup setup, bool with_device = true);
    ~StudioAudio() override;

    juce::AudioDeviceManager& devices() { return devices_; }

    // message thread: the session playing (null while one opens, or when none could)
    StudioSession* session() { return session_.get(); }

    // message thread: called when a session is ready, or could not open (then status() says why)
    std::function<void()> on_session;

    // message thread: what the studio is doing, when it is not playing (opening, an error)
    juce::String status() const;

    // message thread: a session opened at once at this rate and block, without a device (tools)
    void open_now(double sample_rate, int block);

    // message thread: `project` opened in place of the session playing, on the same machine (rate, block, threads);
    // at once without a device, else as a session opens (on_session tells when, status() why it could not)
    void open_project(const StudioProject& project);

    // what the sound card's callback runs: `samples` of each output (the session, or silence), the levels kept
    void process(float* const* outputs, int output_count, int samples);

    // a note played from the interface (the message thread)
    void play(std::size_t instrument, int note, int velocity);

    // since last asked: the highest samples at each ear, and the largest share of a callback's time taken
    std::array<float, 2> ear_peaks();
    float load();

    // any thread: the callbacks that gave the card a glitch since the session opened, counted here (WASAPI counts
    // none), and those the device itself counted (-1: it does not count them)
    std::uint64_t xruns() const;
    int device_xruns() const;

private:
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceIOCallbackWithContext(const float* const* inputs, int input_count, float* const* outputs,
                                          int output_count, int samples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceStopped() override;
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;
    void handleAsyncUpdate() override;

    // installs a session made (null: kept as it is), tells the interface
    void install(std::unique_ptr<StudioSession> made);

    // opens a session for the device's rate and block, off the message thread, unless one already plays them
    void open_for(double sample_rate, int block);

    // what raises each helper of the session's audio thread to its class (none without a device)
    std::function<void()> helper_priority() const;

    static void keep_max(std::atomic<float>& kept, float value);

    juce::AudioDeviceManager devices_;
    bool with_device_;
    StudioSetup setup_; // the next session's
    std::optional<StudioProject> requested_; // message thread: the project asked for the next session

    // swapped under both locks: the audio thread plays it when it can take lock_ at once, MIDI inputs send to it
    // under midi_lock_ (never lock_: the audio thread would lose a block)
    std::unique_ptr<StudioSession> session_;
    juce::SpinLock lock_, midi_lock_;
    double bend_ = 0.0, press_ = 0.0; // the keyboard's wheels, under midi_lock_

    std::thread opener_;
    std::mutex opened_lock_;
    std::unique_ptr<StudioSession> opened_; // what the opener made, for the message thread to install
    juce::String opened_error_;             // or why it could not
    juce::String error_;                    // message thread
    bool opening_ = false;                  // message thread

    std::array<std::atomic<float>, 2> ears_{};
    std::atomic<float> load_{0.0f};
    std::atomic<std::uint64_t> late_{0}, skipped_{0};
};
} // namespace grms::ui
