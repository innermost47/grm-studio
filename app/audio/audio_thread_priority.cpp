// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/audio/audio_thread_priority.hpp"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <avrt.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <mach/thread_policy.h>
#include <pthread.h>
#else
#include <pthread.h>
#include <sched.h>
#endif

namespace grms::ui
{
namespace
{
#if defined(__APPLE__)
// the share of a period a helper may compute before the system may preempt it, as JUCE's realtime threads ask
constexpr double COMPUTATION_SHARE = 0.5;
#elif !defined(_WIN32)
// JUCE's realtime priority (Thread::RealtimeOptions, 5 of 0..10), mapped onto SCHED_RR's range
constexpr int PRIORITY_OF_TEN = 5;
#endif
} // namespace

bool AudioThreadPriority::raise([[maybe_unused]] const juce::AudioWorkgroup& workgroup,
                                [[maybe_unused]] double period_ms)
{
#if defined(_WIN32)
    DWORD task = 0;
    const HANDLE handle = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
    return handle != nullptr && AvSetMmThreadPriority(handle, AVRT_PRIORITY_NORMAL) != FALSE;
#elif defined(__APPLE__)
    const auto ticks = [](double ms) {
        return static_cast<uint32_t>(juce::Time::secondsToHighResolutionTicks(ms / 1000.0));
    };
    thread_time_constraint_policy_data_t policy{};
    policy.period = ticks(period_ms);
    policy.computation = ticks(COMPUTATION_SHARE * period_ms);
    policy.constraint = ticks(period_ms);
    policy.preemptible = true;
    const bool raised = thread_policy_set(pthread_mach_thread_np(pthread_self()), THREAD_TIME_CONSTRAINT_POLICY,
                                          reinterpret_cast<thread_policy_t>(&policy),
                                          THREAD_TIME_CONSTRAINT_POLICY_COUNT) == KERN_SUCCESS;
    // the helper stays in the device's workgroup until it ends
    thread_local juce::WorkgroupToken token;
    if (workgroup)
        workgroup.join(token);
    return raised;
#else
    const int low = sched_get_priority_min(SCHED_RR), high = sched_get_priority_max(SCHED_RR);
    sched_param parameters{};
    parameters.sched_priority = low + (high - low) * PRIORITY_OF_TEN / 10;
    return pthread_setschedparam(pthread_self(), SCHED_RR, &parameters) == 0;
#endif
}
} // namespace grms::ui
