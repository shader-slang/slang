#ifndef SLANG_TEST_WALL_CLOCK_H
#define SLANG_TEST_WALL_CLOCK_H

#include "core/slang-process.h"
#include "core/slang-test-diagnostics.h"
#include "core/slang-test-io-profile.h"

#include <chrono>
#include <cstdio>
#include <mutex>

namespace Slang::TestWallClock
{

using Clock = std::chrono::steady_clock;

inline long long toNanoseconds(Clock::duration elapsed)
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
}

// Time a stage on the runner's main thread.
class Stage
{
public:
    explicit Stage(const char* name)
        : m_name(name)
        , m_start(isTestWallClockDiagnosticEnabled() ? Clock::now() : Clock::time_point{})
    {
    }

    ~Stage() { finish(); }
    Stage(const Stage&) = delete;
    Stage& operator=(const Stage&) = delete;

    void finish()
    {
        if (m_start != Clock::time_point{})
        {
            const auto elapsed = Clock::now() - m_start;
            m_start = {};
            fprintf(
                stderr,
                "SLANG_TEST_WALL_STAGE pid=%u name=%s ns=%lld\n",
                Process::getId(),
                m_name,
                toNanoseconds(elapsed));
        }
    }

private:
    const char* m_name;
    Clock::time_point m_start;
};

enum class Work
{
    Harness,
    FilePreparation,
    Requirements,
    ContextLock,
    Reporter,
    ServerStartup,
    RpcClient,
    RpcWait,
    Process,
    LanguageServer,
    InProcess,
    Count,
};

// Accumulate exclusive elapsed time in each worker. A nested scope changes where elapsed time is
// charged until it returns, so, for example, requirement collection excludes its lock wait.
class Worker
{
public:
    Worker(const char* batch, int index)
        : m_batch(batch), m_index(index)
    {
        if (isTestWallClockDiagnosticEnabled())
        {
            SLANG_ASSERT(!current);
            current = this;
            m_last = Clock::now();
        }
    }

    ~Worker()
    {
        if (current != this)
            return;

        switchTo(Work::Harness);
        current = nullptr;
        TestIOProfile::printAndReset(Process::getId(), 0, m_batch, m_index);

        static constexpr const char* names[] = {
            "harness",
            "file-preparation",
            "requirements",
            "context-lock-wait",
            "reporter",
            "server-startup",
            "rpc-client",
            "rpc-wait",
            "child-process",
            "language-server",
            "in-process",
        };
        static_assert(SLANG_COUNT_OF(names) == int(Work::Count));
        for (int i = 0; i < int(Work::Count); ++i)
        {
            fprintf(
                stderr,
                "SLANG_TEST_WALL_WORK pid=%u batch=%s worker=%d name=%s count=%d ns=%lld\n",
                Process::getId(),
                m_batch,
                m_index,
                names[i],
                m_entries[i],
                toNanoseconds(m_elapsed[i]));
        }
    }

    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    Work switchTo(Work work, bool entering = false)
    {
        const auto now = Clock::now();
        m_elapsed[int(m_work)] += now - m_last;
        m_last = now;
        const auto previous = m_work;
        m_work = work;
        if (entering)
            ++m_entries[int(work)];
        return previous;
    }

    inline static thread_local Worker* current = nullptr;

private:
    const char* m_batch;
    int m_index;
    Work m_work = Work::Harness;
    Clock::time_point m_last;
    Clock::duration m_elapsed[int(Work::Count)] = {};
    int m_entries[int(Work::Count)] = {};
};

class Scope
{
public:
    explicit Scope(Work work)
        : m_worker(Worker::current)
    {
        if (m_worker && work != Work::Count)
            m_previous = m_worker->switchTo(work, true);
    }

    ~Scope() { finish(); }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    void finish()
    {
        if (m_previous != Work::Count)
        {
            m_worker->switchTo(m_previous);
            m_previous = Work::Count;
        }
    }

private:
    Worker* m_worker;
    Work m_previous = Work::Count;
};

// Keep the mutex held for the caller's full critical section. Time only its acquisition.
[[nodiscard]] inline std::unique_lock<std::mutex> lockContext(std::mutex& mutex)
{
    Scope wait(Work::ContextLock);
    return std::unique_lock<std::mutex>(mutex);
}

} // namespace Slang::TestWallClock

#endif
