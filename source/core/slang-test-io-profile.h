#ifndef SLANG_TEST_IO_PROFILE_H
#define SLANG_TEST_IO_PROFILE_H

#include "slang-test-diagnostics.h"

#include <chrono>
#include <cstdio>

namespace Slang::TestIOProfile
{

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

enum class Operation
{
    PollYield,
    PollSleep,
    PipePeek,
    PipeRead,
    PipeWrite,
    ProcessProbe,
    ProcessWait,
    JsonParse,
    Count,
};

struct Counter
{
    uint64_t calls = 0;
    uint64_t empty = 0;
    uint64_t failed = 0;
    uint64_t bytes = 0;
    uint64_t requestedMs = 0;
    long long elapsedNs = 0;
    long long maxNs = 0;
};

// Each worker accumulates its own counters so profiling doesn't introduce a shared I/O lock.
inline thread_local Counter counters[int(Operation::Count)];

inline TimePoint start()
{
#if SLANG_WINDOWS_FAMILY
    if (isTestWallClockDiagnosticEnabled())
        return Clock::now();
#endif
    return {};
}

inline void record(
    Operation op,
    TimePoint started,
    bool failed = false,
    bool empty = false,
    uint64_t bytes = 0,
    uint64_t requestedMs = 0)
{
    if (started == TimePoint{})
        return;

    const auto ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - started).count();
    auto& count = counters[int(op)];
    ++count.calls;
    count.empty += empty;
    count.failed += failed;
    count.bytes += bytes;
    count.requestedMs += requestedMs;
    count.elapsedNs += ns;
    if (ns > count.maxNs)
        count.maxNs = ns;
}

inline void printAndReset(uint32_t pid, uint32_t parent, const char* batch, int worker)
{
    static constexpr const char* names[] = {
        "poll-yield",
        "poll-sleep",
        "pipe-peek",
        "pipe-read",
        "pipe-write",
        "process-probe",
        "process-wait",
        "json-parse",
    };
    static_assert(SLANG_COUNT_OF(names) == int(Operation::Count));
    for (int i = 0; i < int(Operation::Count); ++i)
    {
        auto& count = counters[i];
        if (!count.calls)
            continue;

        fprintf(
            stderr,
            "SLANG_TEST_WALL_IO pid=%u parent=%u batch=%s worker=%d name=%s calls=%llu "
            "empty=%llu failed=%llu bytes=%llu requested_ms=%llu ns=%lld max_ns=%lld\n",
            pid,
            parent,
            batch,
            worker,
            names[i],
            static_cast<unsigned long long>(count.calls),
            static_cast<unsigned long long>(count.empty),
            static_cast<unsigned long long>(count.failed),
            static_cast<unsigned long long>(count.bytes),
            static_cast<unsigned long long>(count.requestedMs),
            count.elapsedNs,
            count.maxNs);
        count = {};
    }
}

} // namespace Slang::TestIOProfile

#endif
