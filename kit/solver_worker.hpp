// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The thread that solves: it sleeps until new settings are requested, solves them (never the same settings twice,
// never again settings that failed) and hands the model to the audio thread through a mailbox. The newest request
// wins: requests made during a solve are coalesced into one.
#pragma once

#include <atomic>
#include <concepts>
#include <condition_variable>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

#include "kit/mailbox.hpp"
#include "kit/solver.hpp"
#include "models/solved.hpp"

namespace grms
{
template <std::equality_comparable Settings, std::copy_constructible Model>
class SolverWorker
{
public:
    explicit SolverWorker(Solver<Settings, Model>& solver) : solver_(solver), thread_([this] { run(); }) {}
    SolverWorker(const SolverWorker&) = delete;
    SolverWorker& operator=(const SolverWorker&) = delete;

    // waits for the solve in progress to end (a solve cannot be interrupted)
    ~SolverWorker()
    {
        {
            const std::lock_guard lock(lock_);
            stopping_ = true;
        }
        wake_.notify_one();
        idle_.notify_all();
        thread_.join();
    }

    // any thread but the audio one: the settings to solve next
    void request(const Settings& settings)
    {
        {
            const std::lock_guard lock(lock_);
            requested_ = settings;
        }
        wake_.notify_one();
    }

    // audio thread: the newest model (null before the first)
    const Model* take() { return models_.take(); }

    // true once a first model has been posted
    bool ready() const { return ready_.load(); }

    // any thread but the audio one: true while a request is waiting or being solved
    bool solving() const
    {
        const std::lock_guard lock(lock_);
        return busy_ || requested_.has_value();
    }

    // any thread but the audio one: blocks until every request made so far is handled (to render offline)
    void wait_idle() const
    {
        std::unique_lock lock(lock_);
        idle_.wait(lock, [this] { return stopping_ || (!busy_ && !requested_.has_value()); });
    }

    // any thread but the audio one: the last model posted (null before the first), to render offline or draw
    std::shared_ptr<const Model> shown_model() const
    {
        const std::lock_guard lock(lock_);
        return shown_;
    }

    // any thread but the audio one: why the last settings could not be solved (empty after a success)
    std::optional<std::string> last_error() const
    {
        const std::lock_guard lock(lock_);
        return last_error_;
    }

private:
    // worker thread: the next settings to solve, or nothing when stopping
    std::optional<Settings> next_request()
    {
        std::unique_lock lock(lock_);
        wake_.wait(lock, [this] { return stopping_ || requested_.has_value(); });
        if (stopping_)
            return std::nullopt;
        std::optional<Settings> next = std::move(requested_);
        requested_.reset();
        busy_ = true;
        return next;
    }

    // worker thread: the request taken is handled
    void handled()
    {
        {
            const std::lock_guard lock(lock_);
            busy_ = false;
        }
        idle_.notify_all();
    }

    void run()
    {
        while (const std::optional<Settings> settings = next_request())
        {
            // these settings were already solved, or tried and failed: not again
            if (!attempted_ || !(*attempted_ == *settings))
            {
                attempted_ = settings;
                solve(*settings);
            }
            handled();
        }
    }

    void solve(const Settings& settings)
    {
        try
        {
            last_ = std::make_unique<Solved<Settings, Model>>(
                Solved<Settings, Model>{settings, solver_.solve(settings, last_.get())});
            publish(last_->model);
        }
        catch (const std::exception& error)
        {
            // the audio keeps the last model it took; nothing of an older solve is patched from now on
            last_.reset();
            const std::lock_guard lock(lock_);
            last_error_ = error.what();
        }
    }

    void publish(const Model& model)
    {
        models_.post(std::make_unique<Model>(model));
        {
            const std::lock_guard lock(lock_);
            shown_ = std::make_shared<const Model>(model);
            last_error_.reset();
        }
        ready_.store(true);
    }

    Solver<Settings, Model>& solver_;
    Mailbox<Model> models_;

    mutable std::mutex lock_; // never taken by the audio thread
    std::condition_variable wake_;          // a request, or the end
    mutable std::condition_variable idle_; // a request handled
    std::optional<Settings> requested_;
    bool busy_ = false; // a request taken by the worker and not handled yet
    bool stopping_ = false;
    std::shared_ptr<const Model> shown_;
    std::optional<std::string> last_error_;

    std::atomic<bool> ready_{false};

    // worker thread only
    std::optional<Settings> attempted_;
    std::unique_ptr<Solved<Settings, Model>> last_;

    std::thread thread_; // last: started once everything above exists, joined before it goes
};
} // namespace grms
