// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Hands a finished object from one producer thread (a solver, the message thread) to the audio thread without a
// lock and without freeing memory on the audio thread.
#pragma once

#include <array>
#include <atomic>
#include <memory>

namespace grms
{
template <class T>
class Mailbox
{
public:
    Mailbox() = default;
    Mailbox(const Mailbox&) = delete;
    Mailbox& operator=(const Mailbox&) = delete;
    ~Mailbox()
    {
        collect();
        delete pending_.load(std::memory_order_acquire);
        delete current_;
    }

    // producer: offers a new object, replacing (and freeing) one the audio thread has not taken yet
    void post(std::unique_ptr<T> object)
    {
        collect();
        delete pending_.exchange(object.release(), std::memory_order_acq_rel);
    }

    // producer: frees what the audio thread has put aside
    void collect()
    {
        for (auto& slot : trash_)
            delete slot.exchange(nullptr, std::memory_order_acquire);
    }

    // audio thread: the newest object (null before the first post); the one it replaces is put aside, freed later by
    // the producer. Two slots are enough for the audio thread never to wait: since the producer's last collect, it can
    // only have replaced the object pending at that collect and the one posted right after it.
    const T* take()
    {
        for (auto& slot : trash_)
            if (slot.load(std::memory_order_acquire) == nullptr)
            {
                if (T* fresh = pending_.exchange(nullptr, std::memory_order_acq_rel))
                {
                    slot.store(current_, std::memory_order_release);
                    current_ = fresh;
                }
                break;
            }
        return current_;
    }

private:
    std::atomic<T*> pending_{nullptr};
    std::array<std::atomic<T*>, 2> trash_{};
    T* current_ = nullptr; // audio thread only
};
} // namespace grms
