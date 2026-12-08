// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The mailbox hands the newest object to the audio thread, frees every object exactly once, and never leaves the
// audio thread on an older object once the producer has stopped posting (a mailbox that did would hang this test
// until ctest's timeout).
#include <atomic>
#include <memory>
#include <thread>

#include "kit/mailbox.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
std::atomic<int> live{0};

// an object that counts how many of its kind are alive
class Counted
{
public:
    explicit Counted(int id) : id_(id) { ++live; }
    Counted(const Counted&) = delete;
    Counted& operator=(const Counted&) = delete;
    ~Counted() { --live; }
    int id() const { return id_; }

private:
    int id_;
};

void check_semantics(test::TestReport& report)
{
    {
        Mailbox<Counted> mailbox;
        report.expect(mailbox.take() == nullptr, "nothing to take before the first post");
        mailbox.post(std::make_unique<Counted>(1));
        report.expect(mailbox.take() != nullptr && mailbox.take()->id() == 1, "the posted object is taken");
        mailbox.post(std::make_unique<Counted>(2));
        mailbox.post(std::make_unique<Counted>(3));
        report.expect(live.load() == 2, "an object replaced before it was taken is freed at once");
        report.expect(mailbox.take()->id() == 3, "the newest object is taken");
        report.expect(mailbox.take()->id() == 3, "taking again keeps the newest object");
        mailbox.collect();
        report.expect(live.load() == 1, "collect frees what the audio thread put aside");
    }
    report.expect(live.load() == 0, "the mailbox frees everything it holds");
}

void check_two_threads(test::TestReport& report)
{
    constexpr int POSTS = 200000;
    bool in_order = true;
    bool bounded = true;
    int last_seen = 0;
    {
        Mailbox<Counted> mailbox;
        std::thread producer([&] {
            for (int id = 1; id <= POSTS; ++id)
                mailbox.post(std::make_unique<Counted>(id));
        });
        // the audio thread: what it takes never goes back in time
        while (last_seen < POSTS)
        {
            if (const Counted* object = mailbox.take())
            {
                in_order = in_order && object->id() >= last_seen;
                last_seen = object->id();
            }
            // current, pending, two put aside, and the one the producer is making
            bounded = bounded && live.load() <= 5;
        }
        producer.join();
        // the producer is idle now: the newest object must still be the one taken
        report.expect(mailbox.take()->id() == POSTS, "the last post is taken although the producer stopped");
    }
    report.expect(in_order, "the objects taken never go back in time");
    report.expect(bounded, "at most five objects alive at once: the audio thread never holds a backlog");
    report.expect(live.load() == 0, "every object of the two threads is freed exactly once");
}
} // namespace

int main()
{
    test::TestReport report("mailbox");
    check_semantics(report);
    check_two_threads(report);
    return report.finish();
}
