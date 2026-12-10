// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A thread that shares the audio thread's blocks (kit/realtime_workers.hpp) must be scheduled like it: at normal
// priority, any process can take its core while it holds a job, and the audio thread then waits for it past its
// deadline. The sound card's own thread gets its class from JUCE; a helper is raised here to the same: MMCSS "Pro
// Audio" on Windows (as JUCE's WASAPI thread), a time constraint over the device's period and its workgroup on macOS,
// SCHED_RR on Linux (when the system allows it: otherwise the helper stays as it was).
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace grms::ui
{
class AudioThreadPriority
{
public:
    // the calling thread raised to the audio thread's class, for a device calling back every `period_ms`, and joined
    // to its `workgroup` where the system keeps one; returns false if the system refused
    static bool raise(const juce::AudioWorkgroup& workgroup, double period_ms);
};
} // namespace grms::ui
