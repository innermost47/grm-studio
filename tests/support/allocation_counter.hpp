// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// grms::test::AllocationCounter: every allocation of the program counted while a scope is open, to show that what the
// audio thread runs allocates nothing. It replaces the global operator new and delete: include it in one test file of
// an executable only. Delete is never inlined, so that no compiler takes the malloc behind new for a mismatch.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace grms::test
{
class AllocationCounter
{
public:
    AllocationCounter() { counting().store(true); }
    ~AllocationCounter() { counting().store(false); }
    AllocationCounter(const AllocationCounter&) = delete;
    AllocationCounter& operator=(const AllocationCounter&) = delete;

    // allocations made while a counter was open, since the program started
    static long counted() { return allocations().load(); }

    static void allocated()
    {
        if (counting().load())
            allocations().fetch_add(1);
    }

private:
    static std::atomic<bool>& counting()
    {
        static std::atomic<bool> on{false};
        return on;
    }
    static std::atomic<long>& allocations()
    {
        static std::atomic<long> count{0};
        return count;
    }
};
} // namespace grms::test

#if defined(_MSC_VER)
#define GRMS_NEVER_INLINED __declspec(noinline)
#else
#define GRMS_NEVER_INLINED __attribute__((noinline))
#endif

void* operator new(std::size_t size)
{
    grms::test::AllocationCounter::allocated();
    if (void* p = std::malloc(size == 0 ? 1 : size))
        return p;
    throw std::bad_alloc();
}
GRMS_NEVER_INLINED void operator delete(void* p) noexcept { std::free(p); }
GRMS_NEVER_INLINED void operator delete(void* p, std::size_t) noexcept { std::free(p); }
