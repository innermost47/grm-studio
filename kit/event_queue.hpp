// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Events from one producer thread (the message thread, a MIDI input) to the audio thread, in order, without a lock
// and without allocating: a ring of fixed capacity. A full ring refuses the newest event, which the producer is told.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>

namespace grms
{
template <class T, std::size_t Capacity>
class EventQueue
{
    static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0, "the capacity is a power of two");

public:
    // producer: false when the ring is full (the event is dropped)
    bool push(const T& event)
    {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail - head_.load(std::memory_order_acquire) == Capacity)
            return false;
        ring_[tail & MASK] = event;
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // consumer: the oldest event, if any
    std::optional<T> pop()
    {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire))
            return std::nullopt;
        const T event = ring_[head & MASK];
        head_.store(head + 1, std::memory_order_release);
        return event;
    }

    // consumer: the oldest event without taking it, if any
    const T* peek() const
    {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        return head == tail_.load(std::memory_order_acquire) ? nullptr : &ring_[head & MASK];
    }

private:
    static constexpr std::size_t MASK = Capacity - 1;

    std::array<T, Capacity> ring_{};
    std::atomic<std::size_t> head_{0}; // the consumer's
    std::atomic<std::size_t> tail_{0}; // the producer's
};
} // namespace grms
