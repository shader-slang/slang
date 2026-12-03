// slang-unix-process.cpp
#include "core/slang-common.h"
#include "core/slang-memory-arena.h"
#include "core/slang-process.h"
#include "core/slang-string-escape-util.h"
#include "core/slang-string-util.h"
#include "core/slang-test-diagnostics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// #include <dirent.h>
#include <chrono>
#include <errno.h>
#include <fcntl.h>
#include <mutex>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/ioctl.h>
#endif

extern char** environ;

namespace Slang
{

// Helper function to read pipe buffer information on Linux.
static void logPipeBufferInfo(int fd, const char* operation)
{
#ifdef __linux__
#ifndef F_GETPIPE_SZ
    static const int kFGetPipeSize = 1032;
#else
    static const int kFGetPipeSize = F_GETPIPE_SZ;
#endif

    int pipeSize = ::fcntl(fd, kFGetPipeSize);
    int pipeBytes = 0;
    if (pipeSize > 0 && ::ioctl(fd, FIONREAD, &pipeBytes) == 0)
    {
        float fillPercent = (float)pipeBytes * 100.0f / (float)pipeSize;
        fprintf(
            stderr,
            "[PIPE-BUFFER] %s fd=%d: %d/%d bytes (%.1f%% full)\n",
            operation,
            fd,
            pipeBytes,
            pipeSize,
            fillPercent);

        // Warn if buffer is getting full.
        if (fillPercent > 75.0f)
        {
            fprintf(
                stderr,
                "[PIPE-WARNING] Buffer nearly full on fd=%d: %.1f%%\n",
                fd,
                fillPercent);
        }
    }
#else
    // Buffer info not available on non-Linux platforms
    (void)fd;
    (void)operation;
#endif
}

class UnixProcess : public Process
{
public:
    // Process
    virtual bool isTerminated() SLANG_OVERRIDE;
    virtual bool waitForTermination(Int timeInMs) SLANG_OVERRIDE;
    virtual void terminate(int32_t returnValue) SLANG_OVERRIDE;
    virtual void kill(int32_t returnValue) SLANG_OVERRIDE;

    UnixProcess(pid_t pid, Stream* const* streams);

protected:
    /// Returns true if terminated
    bool _updateTerminationState(int options);

    bool m_isTerminated = false; ///< True if ths process is terminated
    pid_t m_pid;                 ///< The process id
};

class UnixPipeStream : public Stream
{
public:
    typedef UnixPipeStream ThisType;

    // Stream
    virtual Int64 getPosition() SLANG_OVERRIDE { return 0; }
    virtual SlangResult seek(SeekOrigin origin, Int64 offset) SLANG_OVERRIDE
    {
        SLANG_UNUSED(origin);
        SLANG_UNUSED(offset);
        return SLANG_E_NOT_AVAILABLE;
    }
    virtual SlangResult read(void* buffer, size_t length, size_t& outReadBytes) SLANG_OVERRIDE;
    virtual SlangResult write(const void* buffer, size_t length) SLANG_OVERRIDE;
    virtual bool isEnd() SLANG_OVERRIDE { return m_isClosed; }
    virtual bool canRead() SLANG_OVERRIDE { return _has(FileAccess::Read) && !m_isClosed; }
    virtual bool canWrite() SLANG_OVERRIDE { return _has(FileAccess::Write) && !m_isClosed; }
    virtual void close() SLANG_OVERRIDE;
    virtual SlangResult flush() SLANG_OVERRIDE;

    UnixPipeStream(int fd, FileAccess access, bool isOwned)
        : m_fd(fd), m_access(access), m_isOwned(isOwned), m_isClosed(false)
    {
    }

    ~UnixPipeStream() SLANG_OVERRIDE { close(); }

protected:
    /// This read file descriptor non blocking. Doing so will change the behavior of
    /// read - it can fail and return an error indicating there is no data, instead of blocking.
    /// Currently this mechanism isn't used, as checking via poll seemed to work.
    void _setReadNonBlocking()
    {
        // Makes non blocking
        if (_has(FileAccess::Read))
        {
            // Make non blocking, for read
            fcntl(m_fd, F_SETFL, fcntl(m_fd, F_GETFL) | O_NONBLOCK);
        }
    }
    bool _has(FileAccess access) const { return (Index(access) & Index(m_access)) != 0; }

    bool m_isClosed;     ///< If true this stream has been closed (ie cannot read/write to anymore)
    bool m_isOwned;      ///< True if m_fd is owned by this object.
    FileAccess m_access; ///< Access allowed to this stream - either Read or Write
    int m_fd;            /// The 'file descriptor' for the pipe
};

/* !!!!!!!!!!!!!!!!!!!!!! UnixProcess !!!!!!!!!!!!!!!!!!!!!!!!!!!! */

UnixProcess::UnixProcess(pid_t pid, Stream* const* streams)
    : m_pid(pid)
{
    // Set to an 'odd value'
    m_returnValue = -1;

    for (Index i = 0; i < SLANG_COUNT_OF(m_streams); ++i)
    {
        m_streams[i] = streams[i];
    }
}

bool UnixProcess::_updateTerminationState(int options)
{
    if (!m_isTerminated)
    {
        int childStatus;
        const pid_t terminatedPid = waitpid(m_pid, &childStatus, options);
        if (terminatedPid == -1)
        {
            // Guess we should just mark as terminated
            m_isTerminated = true;

            fprintf(stderr, "error: `waitpid` failed\n");
        }
        else if (terminatedPid == m_pid)
        {
            if (WIFEXITED(childStatus))
            {
                m_returnValue = (int)(int8_t)WEXITSTATUS(childStatus);
            }
            else if (WIFSIGNALED(childStatus))
            {
                // Recorded separately from m_returnValue, which stays at its initial value
                // here. Folding the signal in would have to pick an encoding, and the
                // shell's 128+signal collides with the int8_t range the exit status above
                // uses to round-trip negative return codes.
                m_terminationSignal = WTERMSIG(childStatus);
            }
            m_isTerminated = true;
        }
    }
    return m_isTerminated;
}

bool UnixProcess::isTerminated()
{
    if (m_isTerminated)
    {
        return true;
    }
    return _updateTerminationState(WNOHANG);
}

bool UnixProcess::waitForTermination(Int timeInMs)
{
    // If < 0 we will wait blocking until terminated
    if (timeInMs < 0)
    {
        while (!_updateTerminationState(0))
            ;
        return true;
    }

    // Note that the amount of time waiting is very approximate (we are relying on sleeps time and
    // don't take into account time outside of sleeping)

    // How often to test
    const Int checkRateMs = 100; /// Check every 0.1 seconds

    while (timeInMs > 0)
    {
        if (_updateTerminationState(WNOHANG))
        {
            return true;
        }

        // Work out how long to sleep for
        const Int sleepMs = (timeInMs >= checkRateMs) ? checkRateMs : timeInMs;

        // Sleep
        sleepCurrentThread(sleepMs);

        timeInMs -= sleepMs;
    }

    return _updateTerminationState(WNOHANG);
}

void UnixProcess::terminate(int32_t returnValue)
{
    // Using this mechanism, we can't set a returnValue so just ignore
    SLANG_UNUSED(returnValue);

    if (!isTerminated())
    {
        // Request the process terminates
        ::kill(m_pid, SIGTERM);
    }
}

void UnixProcess::kill(int32_t returnValue)
{
    if (!isTerminated())
    {
        // We waited, lets just terminate with kill
        ::kill(m_pid, SIGKILL);

        // Reap the child process to prevent zombie accumulation.
        // SIGKILL cannot be caught, so waitpid will return promptly.
        int childStatus = 0;
        ::waitpid(m_pid, &childStatus, 0);

        // Set the return value
        m_returnValue = returnValue;
        // Mark as terminated
        m_isTerminated = true;
    }
}

/* !!!!!!!!!!!!!!!!!!!!!! UnixPipeStream !!!!!!!!!!!!!!!!!!!!!!!!!!!! */

void UnixPipeStream::close()
{
    if (!m_isClosed)
    {
        if (m_isOwned)
        {
            ::close(m_fd);
        }

        m_isClosed = true;
        // Make something hopefully invalid
        m_fd = -1;
    }
}

SlangResult UnixPipeStream::flush()
{
#if 0
    // https://stackoverflow.com/questions/43184035/flushing-pipe-without-closing-in-c
    // Makes the case that flushing is not applicable with pipes.
    if (canWrite())
    {
        // We might want to use
        ::fsync(m_fd);
    }
#endif
    return SLANG_OK;
}

SlangResult UnixPipeStream::read(void* buffer, size_t length, size_t& outReadBytes)
{
    const bool pipeDiagnosticsEnabled = isTestPipeDiagnosticEnabled();
    outReadBytes = 0;

    if (!_has(FileAccess::Read))
    {
        return SLANG_E_NOT_AVAILABLE;
    }
    if (m_isClosed)
    {
        return SLANG_OK;
    }

    std::chrono::steady_clock::time_point startTime;
    if (pipeDiagnosticsEnabled)
    {
        startTime = std::chrono::steady_clock::now();
    }

    // Check if it's hung up.
    pollfd pollInfo;

    pollInfo.fd = m_fd;
    pollInfo.events = POLLIN | POLLHUP;
    pollInfo.revents = 0;

    // https://linux.die.net/man/2/poll

    // Return immediately
    const int pollTimeout = 0;

    const int pollResult = ::poll(&pollInfo, 1, pollTimeout);
    if (pollResult < 0)
    {
        return SLANG_FAIL;
    }

    // If there are no poll events, we are done
    if (pollResult == 0)
    {
        return SLANG_OK;
    }

    // If there is data read that first
    if (pollInfo.revents & POLLIN)
    {
        auto count = ::read(m_fd, buffer, length);

        // If it's -1 it seems like an error
        if (count == -1)
        {
            const int err = errno;

            // On non blocking pipe these indicate there could be more to come
            if (err == EAGAIN || err == EWOULDBLOCK)
            {
                return SLANG_OK;
            }
            // Okay - guess we have an error then
            return SLANG_FAIL;
        }

        outReadBytes = size_t(count);

        // The test server inherits the runner's stderr, so diagnostics can write there directly.
        if (pipeDiagnosticsEnabled && count > 0)
        {
            auto endTime = std::chrono::steady_clock::now();
            auto durationMs =
                std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count() /
                1000.0;
            fprintf(
                stderr,
                "[PIPE-READ] fd=%d requested=%zu actual=%zd duration=%.3fms (thread=%zu)\n",
                m_fd,
                length,
                count,
                durationMs,
                getCurrentThreadDiagnosticId());

            // Log pipe buffer status on Linux
            logPipeBufferInfo(m_fd, "READ");

            // Warn if read took more than 50ms
            if (durationMs > 50.0)
            {
                fprintf(
                    stderr,
                    "[PIPE-WARNING] Slow pipe read on fd=%d: %.3fms\n",
                    m_fd,
                    durationMs);
            }
        }

        // If no bytes were wanted, then there could still be bytes in the pipe
        // before a HUP. So don't fall through to check for HUP.
        //
        // If some bytes *were* wanted and none were read, we can allow fall through to
        // handle HUP.
        if (length == 0 || count > 0)
        {
            return SLANG_OK;
        }

        // End of file.
        if (count == 0)
        {
            close();
        }
    }

    if (pollInfo.revents & POLLHUP)
    {
        close();
    }

    if (pollInfo.revents & POLLERR || pollInfo.revents & POLLNVAL)
    {
        return SLANG_FAIL;
    }

    return SLANG_OK;
}

SlangResult UnixPipeStream::write(const void* buffer, size_t length)
{
    const bool pipeDiagnosticsEnabled = isTestPipeDiagnosticEnabled();
    if (!_has(FileAccess::Write))
    {
        return SLANG_E_NOT_AVAILABLE;
    }
    if (m_isClosed)
    {
        // The pipe is closed
        return SLANG_FAIL;
    }

    std::chrono::steady_clock::time_point startTime;
    if (pipeDiagnosticsEnabled)
    {
        startTime = std::chrono::steady_clock::now();
    }

    pollfd pollInfo;

    pollInfo.fd = m_fd;
    pollInfo.events = POLLHUP;
    pollInfo.revents = 0;

    // https://linux.die.net/man/2/poll

    // Return immediately
    const int pollTimeout = 0;

    int pollResult = ::poll(&pollInfo, 1, pollTimeout);
    if (pollResult < 0)
    {
        return SLANG_FAIL;
    }

    if (pollInfo.revents & POLLHUP)
    {
        close();
        return SLANG_FAIL;
    }

    const ssize_t writeResult = ::write(m_fd, buffer, length);
    const int writeErrno = (writeResult < 0) ? errno : 0;

    // Log pipe write operation if debug enabled
    if (pipeDiagnosticsEnabled)
    {
        auto endTime = std::chrono::steady_clock::now();
        auto durationMs =
            std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count() /
            1000.0;

        if (writeResult >= 0)
        {
            fprintf(
                stderr,
                "[PIPE-WRITE] fd=%d requested=%zu actual=%zd duration=%.3fms (thread=%zu)\n",
                m_fd,
                length,
                writeResult,
                durationMs,
                getCurrentThreadDiagnosticId());

            // Log pipe buffer status on Linux
            logPipeBufferInfo(m_fd, "WRITE");

            // Warn if write took more than 50ms or didn't complete fully
            if (durationMs > 50.0)
            {
                fprintf(
                    stderr,
                    "[PIPE-WARNING] Slow pipe write on fd=%d: %.3fms\n",
                    m_fd,
                    durationMs);
            }
            if (size_t(writeResult) != length)
            {
                fprintf(
                    stderr,
                    "[PIPE-WARNING] Partial write on fd=%d: %zd/%zu bytes\n",
                    m_fd,
                    writeResult,
                    length);
            }
        }
        else
        {
            fprintf(
                stderr,
                "[PIPE-ERROR] Write failed on fd=%d: errno=%d duration=%.3fms (thread=%zu)\n",
                m_fd,
                writeErrno,
                durationMs,
                getCurrentThreadDiagnosticId());
        }
    }

    if (writeResult < 0 || size_t(writeResult) != length)
    {
        return SLANG_FAIL;
    }

    return SLANG_OK;
}

/* !!!!!!!!!!!!!!!!!!!!!! Process !!!!!!!!!!!!!!!!!!!!!!!!!!!! */

/* static */ UnownedStringSlice Process::getExecutableSuffix()
{
#if __CYGWIN__
    return UnownedStringSlice::fromLiteral(".exe");
#else
    return UnownedStringSlice::fromLiteral("");
#endif
}

/* static */ StringEscapeHandler* Process::getEscapeHandler()
{
    return StringEscapeUtil::getHandler(StringEscapeUtil::Style::Space);
}

/* static */ SlangResult Process::create(
    const CommandLine& commandLine,
    Process::Flags flags,
    RefPtr<Process>& outProcess)
{
    const bool unreadableStdin = (flags & Process::Flag::UnreadableStdin) != 0;
    const char* whatFailed = nullptr;
    int spawnResult = 0;
    pid_t childPid;

    //
    // Set up command line
    //
    List<char const*> argPtrs;

    const auto& exe = commandLine.m_executableLocation;

    // The command
    argPtrs.add(exe.m_pathOrName.getBuffer());

    // The args - they don't need any explicit escaping
    for (auto arg : commandLine.m_args)
    {
        argPtrs.add(arg.getBuffer());
    }
    argPtrs.add(nullptr);

    //
    // Set up pipes
    //
    int stdinPipe[2] = {-1, -1};
    int stdoutPipe[2] = {-1, -1};
    int stderrPipe[2] = {-1, -1};

    // UnreadableStdin has no parent-side stdin pipe; the child's stdin is opened on the null device
    // instead (below), so stdinPipe stays {-1, -1}.
    //
    // DisableStdErrRedirection is the same shape one stream over, and honouring it here is new.
    // It was Windows-only, so on Unix a caller asking for the child's stderr to be left alone
    // still got it piped -- and a caller that then did not drain that pipe silently discarded
    // everything the child wrote there. slang-test is exactly that caller, which is why
    // test-server diagnostics never reached a Linux CI log.
    const bool redirectStdError = (flags & Process::Flag::DisableStdErrRedirection) == 0;

    bool pipeFailed = false;
    if (!unreadableStdin)
        pipeFailed = pipe(stdinPipe) == -1;
    pipeFailed = pipeFailed || pipe(stdoutPipe) == -1;
    if (redirectStdError)
        pipeFailed = pipeFailed || pipe(stderrPipe) == -1;

    if (pipeFailed)
    {
        whatFailed = "pipe";
    }
    else
    {
        //
        // The meat
        //
        posix_spawn_file_actions_t file_actions;
        posix_spawnattr_t attr;

        if (posix_spawn_file_actions_init(&file_actions) != 0 || posix_spawnattr_init(&attr) != 0)
        {
            whatFailed = "posix_spawn init";
        }
        else
        {
            //
            // Reset signals to default for child processes.
            // The parent may have set SIG_IGN on signals like SIGPIPE;
            // children should get default signal behavior.
            //
            sigset_t sigdefault;
            sigemptyset(&sigdefault);
            sigaddset(&sigdefault, SIGPIPE);
            posix_spawnattr_setsigdefault(&attr, &sigdefault);

            short spawnFlags = 0;
            posix_spawnattr_getflags(&attr, &spawnFlags);
            spawnFlags |= POSIX_SPAWN_SETSIGDEF;
            posix_spawnattr_setflags(&attr, spawnFlags);

            //
            // Stdio redirections
            //
            if (!unreadableStdin)
            {
                posix_spawn_file_actions_adddup2(&file_actions, stdinPipe[0], STDIN_FILENO);
                posix_spawn_file_actions_addclose(&file_actions, stdinPipe[0]);
                posix_spawn_file_actions_addclose(&file_actions, stdinPipe[1]);
            }

            posix_spawn_file_actions_adddup2(&file_actions, stdoutPipe[1], STDOUT_FILENO);
            posix_spawn_file_actions_addclose(&file_actions, stdoutPipe[0]);
            posix_spawn_file_actions_addclose(&file_actions, stdoutPipe[1]);

            // Left untouched when redirection is disabled, so the child inherits this
            // process's stderr and writes straight through to the console or CI log.
            if (redirectStdError)
            {
                posix_spawn_file_actions_adddup2(&file_actions, stderrPipe[1], STDERR_FILENO);
                posix_spawn_file_actions_addclose(&file_actions, stderrPipe[0]);
                posix_spawn_file_actions_addclose(&file_actions, stderrPipe[1]);
            }

            // Open the unreadable stdin LAST: file actions run in order, so this must follow the
            // stdout/stderr close actions above. If the parent's fd 0 was closed, one of the
            // pipe() calls can hand back fd 0, and closing that pipe end afterwards would undo the
            // open and leave the child with a closed (not unreadable) stdin.
            if (unreadableStdin)
                posix_spawn_file_actions_addopen(
                    &file_actions,
                    STDIN_FILENO,
                    "/dev/null",
                    O_WRONLY,
                    0);

            //
            // Set up environment - inherit parent but override LC_ALL=C
            //
            List<char const*> envPtrs;

            for (char** env = environ; *env != nullptr; env++)
            {
                if (strncmp(*env, "LC_ALL=", 7) != 0)
                {
                    envPtrs.add(*env);
                }
            }
            envPtrs.add("LC_ALL=C");
            envPtrs.add(nullptr);

            // WASM doesn't have posix_spawnp, but it also doesn't have things
            // like PATH so it's fine to fall back to posix_spawn (what are we even spawning on WASM
            // anyway)
#if !SLANG_WASM
            if (exe.m_type == ExecutableLocation::Type::Name)
            {
                spawnResult = posix_spawnp(
                    &childPid,
                    argPtrs[0],
                    &file_actions,
                    &attr,
                    (char* const*)&argPtrs[0],
                    (char* const*)&envPtrs[0]);
            }
            else
#endif
            {
                spawnResult = posix_spawn(
                    &childPid,
                    argPtrs[0],
                    &file_actions,
                    &attr,
                    (char* const*)&argPtrs[0],
                    (char* const*)&envPtrs[0]);
            }

            //
            // cleanup
            //
            posix_spawn_file_actions_destroy(&file_actions);
            posix_spawnattr_destroy(&attr);

            if (spawnResult != 0)
            {
                // Only report unexpected errors - ENOENT/EACCES are expected for
                // missing/inaccessible tools
                if (spawnResult != ENOENT && spawnResult != EACCES)
                {
                    whatFailed = "posix_spawn";
                }

                // Don't print messages by default for failed spawns (some are speculative)
                const bool verbose = false;
                if (verbose)
                {
                    fprintf(
                        stderr,
                        "error: posix_spawn for \"%s\" failed: %s\n",
                        argPtrs[0],
                        strerror(spawnResult));
                }
            }
            else
            {
                // Close child-side pipes in parent
                ::close(stdinPipe[0]);
                ::close(stdoutPipe[1]);
                stdinPipe[0] = stdoutPipe[1] = -1;
                if (redirectStdError)
                {
                    ::close(stderrPipe[1]);
                    stderrPipe[1] = -1;
                }

                // Create stream objects for parent-side pipes
                RefPtr<Stream> streams[Index(StdStreamType::CountOf)];
                streams[Index(StdStreamType::Out)] =
                    new UnixPipeStream(stdoutPipe[0], FileAccess::Read, true);
                // Left null when redirection is disabled: there is no parent-side pipe to
                // read, because the child is writing to this process's own stderr. The same
                // shape UnreadableStdin gives StdStreamType::In just below, and what the
                // Windows implementation already leaves behind in this case.
                if (redirectStdError)
                {
                    streams[Index(StdStreamType::ErrorOut)] =
                        new UnixPipeStream(stderrPipe[0], FileAccess::Read, true);
                    stderrPipe[0] = -1;
                }
                if (!unreadableStdin)
                    streams[Index(StdStreamType::In)] =
                        new UnixPipeStream(stdinPipe[1], FileAccess::Write, true);

                // Mark as owned by streams so cleanup doesn't close them
                stdoutPipe[0] = stdinPipe[1] = -1;

                outProcess = new UnixProcess(childPid, streams[0].readRef());
            }
        }
    }

    // Report any error
    if (whatFailed)
    {
        fprintf(
            stderr,
            "error: `%s` failed (%s)\n",
            whatFailed,
            strerror(spawnResult ? spawnResult : errno));
    }

    // Clean up any remaining open pipes
    ::close(stdinPipe[0]);
    ::close(stdinPipe[1]);
    ::close(stdoutPipe[0]);
    ::close(stdoutPipe[1]);
    ::close(stderrPipe[0]);
    ::close(stderrPipe[1]);

    return whatFailed || spawnResult ? SLANG_FAIL : SLANG_OK;
}

/* static */ uint64_t Process::getClockFrequency()
{
    return 1000000000;
}

/* static */ uint64_t Process::getClockTick()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return uint64_t(now.tv_sec) * 1000000000 + now.tv_nsec;
}

/* static */ void Process::sleepCurrentThread(Int timeInMs)
{
    struct timespec timeSpec;

    if (timeInMs >= 1000)
    {
        timeSpec.tv_sec = timeInMs / 1000;
        timeSpec.tv_nsec = (timeInMs % 1000) * 1000 * 1000;
    }
    else if (timeInMs > 0)
    {
        timeSpec.tv_sec = 0;
        timeSpec.tv_nsec = timeInMs * 1000 * 1000;
    }
    else
    {
        timeSpec.tv_sec = 0;
        timeSpec.tv_nsec = 0;
    }
    nanosleep(&timeSpec, nullptr);
}

/* static */ SlangResult Process::getStdStream(StdStreamType type, RefPtr<Stream>& out)
{
    switch (type)
    {
    case StdStreamType::In:
        {
            out = new UnixPipeStream(STDIN_FILENO, FileAccess::Read, false);
            break;
        }
    case StdStreamType::Out:
        {
            out = new UnixPipeStream(STDOUT_FILENO, FileAccess::Write, false);
            break;
        }
    case StdStreamType::ErrorOut:
        {
            out = new UnixPipeStream(STDERR_FILENO, FileAccess::Write, false);
            break;
        }
    default:
        return SLANG_FAIL;
    }
    return SLANG_OK;
}

uint32_t Process::getId()
{
    return getpid();
}

} // namespace Slang
