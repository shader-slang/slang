// unit-test-replay-common.h
// Common includes and helpers for replay unit tests

#pragma once

// Include cpp files directly to access internal symbols not exported from slang DLL
#include "core/slang-file-system.h"
#include "core/slang-io.h"
#include "core/slang-process.h"
#include "slang-record-replay/proxy/proxy-base.h"
#include "slang-record-replay/proxy/proxy-global-session.h"
#include "slang-record-replay/replay-context.h"
#include "unit-test/slang-unit-test.h"

#include <cstring>

using namespace Slang;
using namespace SlangRecord;

inline ReplayContext& ctx()
{
    return ReplayContext::get();
}

class ScopedReplayContext
{
public:
    ScopedReplayContext() { ctx().reset(); }

    ~ScopedReplayContext() { ctx().reset(); }
};

// Returns a replay base directory that only the calling test in the calling process uses,
// for example ".slang-replays-test-LoadLatestReplay-1234". slang-test runs unit tests in
// parallel test-server processes from the same working directory. If two processes share one
// base directory, a test that looks for the newest folder (for example with loadLatestReplay())
// can find a folder that another process created. Because the name has the process ID,
// each process uses a directory of its own. Because the name has the test name, two tests
// in one process do not share a directory.
inline String getTestReplayDirectory(const char* testName)
{
    StringBuilder builder;
    builder << ".slang-replays-test-" << testName << "-" << Process::getId();
    return builder.produceString();
}

/// Gives a filesystem replay test a directory that no other test-server process will use.
///
/// The test name separates replay tests within one process, while the process ID separates
/// parallel test servers and independently launched slang-test processes. Cleanup resets the
/// context first so that no mirror files remain open when the directory is removed.
class ScopedReplayTestDirectory
{
public:
    explicit ScopedReplayTestDirectory(const char* testName)
    {
        m_previousReplayDirectory = ctx().getReplayDirectory();

        m_path = getTestReplayDirectory(testName);

        Path::removeNonEmpty(m_path);
        ctx().setReplayDirectory(m_path.getBuffer());
    }

    ~ScopedReplayTestDirectory()
    {
        ctx().reset();
        Path::removeNonEmpty(m_path);
        ctx().setReplayDirectory(m_previousReplayDirectory.getBuffer());
    }

    const String& getPath() const { return m_path; }

private:
    String m_path;
    String m_previousReplayDirectory;
};


// Force the singleton ReplayContext back to a clean state on entry and exit so
// the test sees Mode::Idle regardless of how the previous test in this process
// finished (including aborts or assertion paths that skipped the dtor).
#define REPLAY_TEST ScopedReplayContext _scopedReplayContext;

// =============================================================================
// Helper: Round-trip test template
// Writes a value, creates a reader, reads it back, and compares
// =============================================================================

template<typename T>
static bool roundTripValue(T writeValue, T& readValue)
{
    ctx().reset();
    ctx().setMode(Mode::Record);
    ctx().record(RecordFlag::None, writeValue);

    ctx().switchToPlayback();
    ctx().record(RecordFlag::None, readValue);

    return ctx().getStream().atEnd();
}

template<typename T>
static bool roundTripCheck(T value)
{
    T readValue{};
    bool atEnd = roundTripValue(value, readValue);
    return atEnd && (readValue == value);
}
