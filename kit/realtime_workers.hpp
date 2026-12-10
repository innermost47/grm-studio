// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Helper threads that share a block's jobs with the audio thread: run(count, job) hands out the indices 0..count-1, the
// audio thread takes some itself, and returns when every job is done. Each index is run exactly once, by whichever
// thread claims it first; nothing is allocated and nothing is locked on the way. Between runs a helper spins for a
// while (it answers at once), then sleeps until the next run wakes it.
//
// One word says what can be claimed: the run's number, its count of jobs and the next index. A helper claims an index
// by moving that word on; it can never take an index of a run that is over, since the number would no longer match.
// The job itself is read only once an index is held: the run cannot end before that index is done.
//
// The constructor starts the helpers (it allocates); `on_start`, if given, runs first on each of them (an application
// raises their priority there, or joins them to the audio device's workgroup).
#pragma once

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#elif defined(_M_ARM64)
#include <intrin.h>
#endif

namespace grms
{
class RealtimeWorkers
{
public:
    // the most jobs one run hands out
    static constexpr std::size_t MAX_JOBS = 0xffff;

    // `helpers` threads besides the audio thread, each spinning `spin_seconds` after a run before it sleeps
    explicit RealtimeWorkers(std::size_t helpers, double spin_seconds, std::function<void()> on_start = {})
        : spin_(std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(spin_seconds))),
          on_start_(std::move(on_start))
    {
        threads_.reserve(helpers);
        for (std::size_t h = 0; h < helpers; ++h)
            threads_.emplace_back([this] { help(); });
    }

    RealtimeWorkers(const RealtimeWorkers&) = delete;
    RealtimeWorkers& operator=(const RealtimeWorkers&) = delete;

    ~RealtimeWorkers()
    {
        stopping_.store(true, std::memory_order_release);
        word_.fetch_add(RUN, std::memory_order_acq_rel); // a new number, no job: every helper looks up
        word_.notify_all();
        for (std::thread& thread : threads_)
            thread.join();
    }

    std::size_t helpers() const { return threads_.size(); }

    // job(i) for every i in 0..count-1, on this thread and the helpers; returns when all are done. One run at a time,
    // always from the same thread.
    template <class Job> void run(std::size_t count, Job& job)
    {
        if (count == 0)
            return;
        if (count > MAX_JOBS)
            throw std::length_error("RealtimeWorkers: too many jobs in one run");
        call_ = [](void* context, std::size_t index) { (*static_cast<Job*>(context))(index); };
        context_ = &job;
        remaining_.store(count, std::memory_order_relaxed);
        run_ = (run_ + 1) & RUN_MASK;
        word_.store(run_ * RUN | count * COUNT, std::memory_order_release);
        word_.notify_all();
        work();
        while (remaining_.load(std::memory_order_acquire) != 0)
            relax();
    }

private:
    using Clock = std::chrono::steady_clock;

    // the word: the run's number above bit 32, its count of jobs from bit 16, the next index below
    static constexpr std::uint64_t RUN = std::uint64_t{1} << 32, COUNT = std::uint64_t{1} << 16;
    static constexpr std::uint64_t RUN_MASK = 0xffffffff;

    static std::size_t index_of(std::uint64_t word) { return static_cast<std::size_t>(word & 0xffff); }
    static std::size_t count_of(std::uint64_t word) { return static_cast<std::size_t>((word >> 16) & 0xffff); }

    static void relax()
    {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
        _mm_pause();
#elif defined(__aarch64__) || defined(_M_ARM64)
#if defined(_MSC_VER) && !defined(__clang__)
        __yield();
#else
        asm volatile("yield");
#endif
#else
        std::this_thread::yield();
#endif
    }

    // claims and runs indices of the run under way until none is left; returns the word last seen
    std::uint64_t work()
    {
        std::uint64_t word = word_.load(std::memory_order_acquire);
        while (index_of(word) < count_of(word))
        {
            if (!word_.compare_exchange_weak(word, word + 1, std::memory_order_acq_rel, std::memory_order_acquire))
                continue; // `word` now holds what another thread left
            call_(context_, index_of(word)); // the index is held: the run, and its job, stay until it is done
            remaining_.fetch_sub(1, std::memory_order_acq_rel);
            word = word_.load(std::memory_order_acquire);
        }
        return word;
    }

    void help()
    {
        if (on_start_)
            on_start_();
        std::uint64_t seen = word_.load(std::memory_order_acquire);
        while (!stopping_.load(std::memory_order_acquire))
        {
            const Clock::time_point until = Clock::now() + spin_;
            std::uint64_t word = word_.load(std::memory_order_acquire);
            for (unsigned spins = 0; word == seen; ++spins)
            {
                relax();
                if (spins % 64 == 63 && Clock::now() >= until)
                    word_.wait(seen, std::memory_order_acquire);
                word = word_.load(std::memory_order_acquire);
            }
            seen = work();
        }
    }

    std::atomic<std::uint64_t> word_{0};
    std::atomic<std::size_t> remaining_{0};
    std::atomic<bool> stopping_{false};
    std::uint64_t run_ = 0;
    void (*call_)(void*, std::size_t) = nullptr;
    void* context_ = nullptr;
    Clock::duration spin_;
    std::function<void()> on_start_;
    std::vector<std::thread> threads_;
};
} // namespace grms
