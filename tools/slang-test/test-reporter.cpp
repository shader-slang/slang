// test-reporter.cpp
#include "test-reporter.h"

#include "core/slang-process-util.h"
#include "core/slang-string-util.h"
#include "core/slang-test-diagnostics.h"
#include "options.h"
#include "test-wall-clock.h"

#include <mutex>
#include <stdio.h>
#include <stdlib.h>

using namespace Slang;

/* static */ TestReporter* TestReporter::s_reporter = nullptr;

String makeUnitTestKey(const UnownedStringSlice& moduleName, const UnownedStringSlice& testName)
{
    StringBuilder key;
    key << moduleName << "/" << testName << ".internal";
    return key.produceString();
}

static void appendXmlEncode(char c, StringBuilder& out)
{
    switch (c)
    {
    case '&':
        out << "&amp;";
        break;
    case '<':
        out << "&lt;";
        break;
    case '>':
        out << "&gt;";
        break;
    case '\'':
        out << "&apos;";
        break;
    case '"':
        out << "&quot;";
        break;
    default:
        out.append(c);
    }
}

static bool isXmlEncodeChar(char c)
{
    switch (c)
    {
    case '&':
    case '<':
    case '>':
        {
            return true;
        }
    }
    return false;
}

static void appendXmlEncode(const String& in, StringBuilder& out)
{
    const char* cur = in.getBuffer();
    const char* end = cur + in.getLength();

    while (cur < end)
    {
        const char* start = cur;
        // Look for a run of non encoded
        while (cur < end && !isXmlEncodeChar(*cur))
        {
            cur++;
        }
        // Write it
        if (cur > start)
        {
            out.append(start, UInt(end - start));
        }

        // if not at the end, we must be on an xml encoded character, so just output it xml encoded.
        if (cur < end)
        {
            const char encodeChar = *cur++;
            SLANG_ASSERT(isXmlEncodeChar(encodeChar));
            appendXmlEncode(encodeChar, out);
        }
    }
}

TestReporter::TestReporter()
    : m_outputMode(TestOutputMode::Default)
{
    m_totalTestCount = 0;
    m_passedTestCount = 0;
    m_failedTestCount = 0;
    m_ignoredTestCount = 0;
    m_expectedFailedTestCount = 0;
    m_maxFailTestResults = 10;

    m_inTest = false;
    m_dumpOutputOnFailure = false;
    m_verbosity = VerbosityLevel::Info;
}

Result TestReporter::init(const Options& options, bool isSubReporter)
{
    m_outputMode = options.outputMode;
    m_isSubReporter = isSubReporter;
    m_dumpOutputOnFailure = options.dumpOutputOnFailure;
    m_verbosity = options.verbosity;
    m_hideIgnored = options.hideIgnored;

    // Deep copy the expected failure list to avoid sharing ref-counted
    // StringRepresentation objects across threads (RefObject::referenceCount
    // is not atomic, so concurrent addReference/releaseReference from
    // multiple threads causes data races and heap corruption).
    m_expectedFailureList.clear();
    for (const auto& s : options.expectedFailureList)
    {
        m_expectedFailureList.add(String(s.getUnownedSlice()));
    }

    return SLANG_OK;
}

TestReporter::~TestReporter() {}

bool TestReporter::canWriteStdError() const
{
    switch (m_outputMode)
    {
    case TestOutputMode::XUnit:
    case TestOutputMode::XUnit2:
        {
            return false;
        }
    default:
        return true;
    }
}

void TestReporter::startTest(const char* testName)
{
    // Must be in a suite
    SLANG_ASSERT(m_suiteStack.getCount());
    SLANG_ASSERT(!m_inTest);

    m_inTest = true;

    m_numCurrentResults = 0;
    m_numFailResults = 0;

    m_currentInfo = TestInfo();
    m_currentInfo.name = testName;
    m_currentMessage.clear();
    m_currentTestStartTime = isTestTimingDiagnosticEnabled()
                                 ? std::chrono::steady_clock::now()
                                 : std::chrono::steady_clock::time_point{};
}

void TestReporter::endTest()
{
    TestWallClock::Scope timing(TestWallClock::Work::Reporter);
    SLANG_ASSERT(m_suiteStack.getCount());
    SLANG_ASSERT(m_inTest);

    m_currentInfo.message = m_currentMessage;
    if (m_currentTestStartTime != std::chrono::steady_clock::time_point{} &&
        m_currentInfo.executionTime <= 0.0)
    {
        const auto endTime = std::chrono::steady_clock::now();
        m_currentInfo.executionTime =
            std::chrono::duration_cast<std::chrono::microseconds>(endTime - m_currentTestStartTime)
                .count() /
            1000000.0;
    }

    _addResult(m_currentInfo);

    m_inTest = false;
}

void TestReporter::addResult(TestResult result)
{
    TestWallClock::Scope timing(TestWallClock::Work::Reporter);
    SLANG_ASSERT(m_inTest);

    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (result == TestResult::Fail && isExpectedFailure(m_currentInfo.name))
        result = TestResult::ExpectedFail;
    m_currentInfo.testResult = combine(m_currentInfo.testResult, result);
    m_numCurrentResults++;
}

TestResult TestReporter::getResult() const
{
    return m_currentInfo.testResult;
}

void TestReporter::addExecutionTime(double time)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    m_currentInfo.executionTime = time;
}

void TestReporter::_outputTimingSummary()
{
    if (!m_totalTestCount)
        return;

    double totalTimeMs = 0.0;
    double passedTimeMs = 0.0;
    double failedTimeMs = 0.0;
    double ignoredTimeMs = 0.0;
    double expectedFailTimeMs = 0.0;
    int executedTestCount = 0;

    for (const auto& testInfo : m_testInfos)
    {
        double timeMs = testInfo.executionTime * 1000.0;
        totalTimeMs += timeMs;
        if (testInfo.testResult != TestResult::Ignored)
        {
            executedTestCount++;
        }
        switch (testInfo.testResult)
        {
        case TestResult::Pass:
            passedTimeMs += timeMs;
            break;
        case TestResult::Fail:
            failedTimeMs += timeMs;
            break;
        case TestResult::Ignored:
            ignoredTimeMs += timeMs;
            break;
        case TestResult::ExpectedFail:
            expectedFailTimeMs += timeMs;
            break;
        default:
            break;
        }
    }

    fprintf(stderr, "\n[TIMING-SUMMARY] Test Execution Timing\n");
    fprintf(stderr, "%-20s %8s %12s %12s\n", "Category", "Count", "Total(ms)", "Avg(ms)");
    fprintf(stderr, "--------------------------------------------------------\n");
    fprintf(
        stderr,
        "%-20s %8d %12.3f %12.3f\n",
        "Executed tests",
        executedTestCount,
        totalTimeMs,
        executedTestCount > 0 ? totalTimeMs / executedTestCount : 0.0);
    fprintf(
        stderr,
        "%-20s %8d %12.3f %12.3f\n",
        "Passed",
        m_passedTestCount,
        passedTimeMs,
        m_passedTestCount > 0 ? passedTimeMs / m_passedTestCount : 0.0);
    fprintf(
        stderr,
        "%-20s %8d %12.3f %12.3f\n",
        "Failed",
        m_failedTestCount,
        failedTimeMs,
        m_failedTestCount > 0 ? failedTimeMs / m_failedTestCount : 0.0);
    if (m_expectedFailedTestCount > 0)
    {
        fprintf(
            stderr,
            "%-20s %8d %12.3f %12.3f\n",
            "Expected failures",
            m_expectedFailedTestCount,
            expectedFailTimeMs,
            m_expectedFailedTestCount > 0 ? expectedFailTimeMs / m_expectedFailedTestCount : 0.0);
    }
    if (m_ignoredTestCount > 0)
    {
        fprintf(
            stderr,
            "%-20s %8d %12.3f %12.3f\n",
            "Ignored",
            m_ignoredTestCount,
            ignoredTimeMs,
            m_ignoredTestCount > 0 ? ignoredTimeMs / m_ignoredTestCount : 0.0);
    }
    fprintf(stderr, "\n");
}

void TestReporter::addResultWithLocation(
    TestResult result,
    const char* testText,
    const char* file,
    int line)
{
    SLANG_ASSERT(m_inTest);

    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    result = adjustResult(m_currentInfo.name.getUnownedSlice(), result);

    m_numCurrentResults++;

    m_currentInfo.testResult = combine(m_currentInfo.testResult, result);
    if (result != TestResult::Fail)
    {
        // We don't need to output the result if it
        return;
    }

    m_numFailResults++;

    if (m_maxFailTestResults > 0)
    {
        if (m_numFailResults > m_maxFailTestResults)
        {
            if (m_numFailResults == m_maxFailTestResults + 1)
            {
                // It's a failure, but to show that there are more than are going to be shown, just
                // show '...'
                message(TestMessageType::TestFailure, "...");
            }
            return;
        }
    }

    StringBuilder buf;
    buf << testText << " - " << file << " (" << line << ")";

    message(TestMessageType::TestFailure, buf);
}

void TestReporter::addResultWithLocation(
    bool testSucceeded,
    const char* testText,
    const char* file,
    int line)
{
    addResultWithLocation(
        testSucceeded ? TestResult::Pass : TestResult::Fail,
        testText,
        file,
        line);
}

TestResult TestReporter::addTest(const String& testName, bool isPass)
{
    const TestResult res = isPass ? TestResult::Pass : TestResult::Fail;
    addTest(testName, res);
    return res;
}

void TestReporter::consolidateWith(TestReporter* other)
{
    TestWallClock::Scope timing(TestWallClock::Work::Reporter);
    m_testInfos.addRange(other->m_testInfos);
    m_failedTestCount += other->m_failedTestCount;
    m_ignoredTestCount += other->m_ignoredTestCount;
    m_passedTestCount += other->m_passedTestCount;
    m_expectedFailedTestCount += other->m_expectedFailedTestCount;
    m_totalTestCount += other->m_totalTestCount;
    m_testServerLossCount += other->m_testServerLossCount;
    m_testServerLossTests.addRange(other->m_testServerLossTests);
    m_testServerProtocolErrorCount += other->m_testServerProtocolErrorCount;
    m_testServerProtocolErrorTests.addRange(other->m_testServerProtocolErrorTests);

    // A deferral and the final result that redeems it can be recorded by two different
    // sub-reporters, because the retry pass is run by a fresh set of threads. Merge both sets and
    // let reconcilePendingRetries() match them up once everything has been consolidated.
    for (const auto& name : other->m_pendingRetryTests)
        m_pendingRetryTests.add(name);
    for (const auto& name : other->m_redeemingResultTests)
        m_redeemingResultTests.add(name);
    for (const auto& name : other->m_ignoredTests)
        m_ignoredTests.add(name);
    for (const auto& name : other->m_dispatchFailures)
        m_dispatchFailures.add(name);
    m_dispatchFailureCount += other->m_dispatchFailureCount;
}

void TestReporter::recordTestServerLoss()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    m_testServerLossCount++;
    // Name it. A single loss is noise, but the same test appearing night after night is the
    // shortlist for whatever is killing the servers -- and that pattern is only visible if
    // the victim is recorded even when it went on to pass.
    if (m_inTest && m_currentInfo.name.getLength())
    {
        m_testServerLossTests.add(m_currentInfo.name);
    }
}

void TestReporter::recordTestServerProtocolError()
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    m_testServerProtocolErrorCount++;
    // Named for the same reason a loss is: one is noise, a test recurring is the shortlist
    // for whatever is corrupting the channel.
    if (m_inTest && m_currentInfo.name.getLength())
    {
        m_testServerProtocolErrorTests.add(m_currentInfo.name);
    }
}

void TestReporter::dumpOutputDifference(const String& expectedOutput, const String& actualOutput)
{
    StringBuilder builder;

    StringUtil::appendFormat(
        builder,
        "ERROR:\n"
        "EXPECTED{{{\n%s}}}\n"
        "ACTUAL{{{\n%s}}}\n",
        expectedOutput.getBuffer(),
        actualOutput.getBuffer());

    // Add to the m_currentInfo
    message(TestMessageType::TestFailure, builder);
}

static char _getTeamCityEscapeChar(char c)
{
    switch (c)
    {
    case '|':
        return '|';
    case '\'':
        return '\'';
    case '\n':
        return 'n';
    case '\r':
        return 'r';
    case '[':
        return '[';
    case ']':
        return ']';
    default:
        return 0;
    }
}

static void _appendEncodedTeamCityString(const UnownedStringSlice& in, StringBuilder& builder)
{
    const char* start = in.begin();
    const char* cur = start;
    const char* end = in.end();

    for (const char* cur = start; cur < end; cur++)
    {
        const char c = *cur;
        const char escapeChar = _getTeamCityEscapeChar(c);
        if (escapeChar)
        {
            // Flush
            if (cur > start)
            {
                builder.append(start, UInt(cur - start));
            }

            builder.append('|');
            builder.append(escapeChar);
            start = cur + 1;
        }
    }

    // Flush the end
    if (end > start)
    {
        builder.append(start, UInt(end - start));
    }
}

static void _appendTime(double timeInSec, StringBuilder& out)
{
    SLANG_ASSERT(timeInSec >= 0.0);
    if (timeInSec == 0.0 || timeInSec >= 1.0)
    {
        out << timeInSec << "s";
        return;
    }
    timeInSec *= 1000.0f;
    if (timeInSec > 1.0f)
    {
        out << timeInSec << "ms";
        return;
    }
    timeInSec *= 1000.0f;
    if (timeInSec > 1.0f)
    {
        out << timeInSec << "us";
        return;
    }

    timeInSec *= 1000.0f;
    out << timeInSec << "ns";
}

void TestReporter::_addResult(TestInfo info)
{
    // If test result is still uninitialized, no result was ever set for this test
    // This likely indicates a bug in the test framework usage
    if (info.testResult == TestResult::Uninitialized)
    {
        SLANG_ASSERT(!"Test ended without setting a result - this is likely a bug");
        // Don't count uninitialized tests in statistics
        return;
    }

    // If test is pending retry, don't count it in any statistics yet.
    // The test will be re-run and reported again with a final result; remember the deferral so
    // reconcilePendingRetries() can fail the test if that never happens.
    if (info.testResult == TestResult::PendingRetry)
    {
        m_pendingRetryTests.add(info.name);
        if (!m_suppressConsoleOutput)
        {
            printf("failed(pending retry) '%S'\n", info.name.toWString().begin());
            fflush(stdout);
        }
        return;
    }

    // A verdict -- Pass, Fail, ExpectedFail -- redeems an earlier deferral of the same test.
    // Ignored does not. A test is deferred because it *ran and failed*; a retry that skips it
    // produces no verdict and so refutes nothing, leaving the first-pass failure standing for
    // reconcilePendingRetries() to count. Treating Ignored as final is how a real failure
    // disappeared from a run: deferred on the first pass, ignored on the retry, and under
    // -hide-ignored not even counted as ignored, so it left no trace in the totals at all.
    //
    // Recorded before the hidden-ignored return below, because being hidden from the output does
    // not make a verdict any less final.
    // Record what this result *is*; whether it redeems a deferral is decided by
    // reconcilePendingRetries(), after consolidation. It cannot be decided here: the deferral and
    // the retry are reported by different sub-reporters, so this one does not know whether the
    // first attempt ever reached the test.
    if (info.testResult == TestResult::Ignored)
        m_ignoredTests.add(info.name);
    else
        m_redeemingResultTests.add(info.name);

    if (info.testResult == TestResult::Ignored && m_hideIgnored)
    {
        return;
    }

    info.testResult = adjustResult(info.name.getUnownedSlice(), info.testResult);

    m_totalTestCount++;

    switch (info.testResult)
    {
    case TestResult::Fail:
        m_failedTestCount++;
        break;

    case TestResult::Pass:
        m_passedTestCount++;
        break;
    case TestResult::ExpectedFail:
        m_expectedFailedTestCount++;
        break;

    case TestResult::Ignored:
        m_ignoredTestCount++;
        break;

    default:
        SLANG_ASSERT(!"unexpected");
        break;
    }

    m_testInfos.add(info);

    auto defaultOutputFunc = [this](const TestInfo& info)
    {
        // Skip output for passed/ignored tests if verbosity < Info
        if (m_verbosity < VerbosityLevel::Info)
        {
            if (info.testResult == TestResult::Pass || info.testResult == TestResult::Ignored)
            {
                return;
            }
        }

        char const* resultString = "UNEXPECTED";
        switch (info.testResult)
        {
        case TestResult::Fail:
            resultString = "FAILED";
            break;
        case TestResult::ExpectedFail:
            resultString = "failed(expected)";
            break;
        case TestResult::Pass:
            resultString = "passed";
            break;
        case TestResult::Ignored:
            resultString = "ignored";
            break;
        default:
            SLANG_ASSERT(!"unexpected");
            break;
        }

        StringBuilder buffer;
        if (info.executionTime > 0.0f)
        {
            _appendTime(info.executionTime, buffer);
        }
        printf(
            "%s test: '%S' %s\n",
            resultString,
            info.name.toWString().begin(),
            buffer.getBuffer());
        fflush(stdout);
    };

    // Everything above this point is accounting -- counters and m_testInfos --
    // and still happens. Only the reporting below is skipped.
    if (m_suppressConsoleOutput)
        return;

    switch (m_outputMode)
    {
    default:
        {
            defaultOutputFunc(info);
            break;
        }
    case TestOutputMode::TeamCity:
        {
            StringBuilder escapedTestName;
            _appendEncodedTeamCityString(info.name.getUnownedSlice(), escapedTestName);

            printf("##teamcity[testStarted name='%s']\n", escapedTestName.begin());

            switch (info.testResult)
            {
            case TestResult::Fail:
                {
                    if (info.message.getLength())
                    {
                        StringBuilder escapedMessage;
                        _appendEncodedTeamCityString(
                            info.message.getUnownedSlice(),
                            escapedMessage);
                        printf(
                            "##teamcity[testFailed name='%s' message='%s']\n",
                            escapedTestName.begin(),
                            escapedMessage.begin());
                    }
                    else
                    {
                        printf("##teamcity[testFailed name='%s']\n", escapedTestName.begin());
                    }
                    break;
                }
            case TestResult::Pass:
            case TestResult::ExpectedFail:
                {
                    StringBuilder message;
                    message << info.message;
                    // Add execution time if one is set
                    if (info.executionTime > 0.0)
                    {
                        if (message.getLength())
                        {
                            message << " ";
                        }
                        _appendTime(info.executionTime, message);
                    }

                    if (message.getLength())
                    {
                        StringBuilder escapedMessage;
                        _appendEncodedTeamCityString(message.getUnownedSlice(), escapedMessage);
                        printf(
                            "##teamcity[testStdOut name='%s' out='%s']\n",
                            escapedTestName.begin(),
                            escapedMessage.begin());
                    }
                    break;
                }
            case TestResult::Ignored:
                {
                    if (info.message.getLength())
                    {
                        StringBuilder escapedMessage;
                        _appendEncodedTeamCityString(
                            info.message.getUnownedSlice(),
                            escapedMessage);

                        printf(
                            "##teamcity[testIgnored name='%s' message='%s']\n",
                            escapedTestName.begin(),
                            escapedMessage.begin());
                    }
                    else
                    {
                        printf("##teamcity[testIgnored name='%s']\n", escapedTestName.begin());
                    }
                    break;
                }
            default:
                SLANG_ASSERT(!"unexpected");
                break;
            }

            printf("##teamcity[testFinished name='%s']\n", escapedTestName.begin());
            fflush(stdout);
            break;
        }
    case TestOutputMode::XUnit2:
    case TestOutputMode::XUnit:
        {
            // Don't output anything -> we'll output all in one go at the end
            break;
        }
    case TestOutputMode::AppVeyor:
        {
            char const* resultString = "None";
            switch (info.testResult)
            {
            case TestResult::Fail:
                resultString = "Failed";
                break;
            case TestResult::Pass:
                resultString = "Passed";
                break;
            case TestResult::Ignored:
                resultString = "Ignored";
                break;
            case TestResult::ExpectedFail:
                resultString = "ExpectedFail";
                break;

            default:
                SLANG_ASSERT(!"unexpected");
                break;
            }

            // https://www.appveyor.com/docs/build-worker-api/#add-tests

            CommandLine cmdLine;
            cmdLine.setExecutableLocation(ExecutableLocation("appveyor"));
            cmdLine.addArg("AddTest");
            cmdLine.addArg(info.name);
            cmdLine.addArg("-FileName");
            // TODO: this isn't actually a file name in all cases
            cmdLine.addArg(info.name);
            cmdLine.addArg("-Framework");
            cmdLine.addArg("slang-test");
            cmdLine.addArg("-Outcome");
            cmdLine.addArg(resultString);

            // If has execution time output it
            if (info.executionTime > 0.0)
            {
                StringBuilder builder;
                _appendTime(info.executionTime, builder);
                cmdLine.addArg("-StdOut");
                cmdLine.addArg(builder);
            }

            ExecuteResult exeRes;
            SlangResult res = ProcessUtil::execute(cmdLine, exeRes);

            if (SLANG_FAILED(res))
            {
                messageFormat(
                    TestMessageType::Info,
                    "failed to add appveyor test results for '%S'\n",
                    info.name.toWString().begin());

#if 0
                String cmdLineString = ProcessUtil::getCommandLineString(cmdLine);
                fprintf(stderr, "[%d] TEST RESULT: %s {%d} {%s} {%s}\n", err, cmdLineString.getBuffer(),
                    exeRes.resultCode,
                    exeRes.standardOutput.begin(),
                    exeRes.standardError.begin());
#endif
            }
            defaultOutputFunc(info);
            break;
        }
    }
}

void TestReporter::addTest(const String& testName, TestResult testResult)
{
    // Can't add this way if in test
    SLANG_ASSERT(!m_inTest);

    TestInfo info;
    info.name = testName;
    info.testResult = testResult;
    _addResult(info);
}

void TestReporter::message(TestMessageType type, const String& message)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    if (type == TestMessageType::Info)
    {
        if (m_verbosity == VerbosityLevel::Verbose && canWriteStdError())
        {
            fputs(message.getBuffer(), stderr);
        }
        fflush(stderr);
        // Just dump out if can dump out
        return;
    }

    if (canWriteStdError())
    {
        fprintf(stderr, "[%s] ", m_currentInfo.name.getBuffer());
        if (type == TestMessageType::RunError || type == TestMessageType::TestFailure)
        {
            fputs(message.getBuffer(), stderr);
            fprintf(stderr, "\n");
        }
        else
        {
            fputs(message.getBuffer(), stderr);
        }
        fflush(stderr);
    }

    if (m_currentMessage.getLength() > 0)
    {
        m_currentMessage << "\n";
    }

    if (m_currentInfo.name.getLength())
        m_currentMessage << "[" << m_currentInfo.name << "] ";
    m_currentMessage.append(message);
}

void TestReporter::messageFormat(TestMessageType type, char const* format, ...)
{
    StringBuilder builder;

    va_list args;
    va_start(args, format);
    StringUtil::append(format, args, builder);
    va_end(args);

    message(type, builder);
}

void TestReporter::message(TestMessageType type, const char* messageContent)
{
    message(type, String(messageContent));
}


String TestReporter::describeUnredeemedRetry(const String& testKey)
{
    // Built rather than printed so a test can read it: this is the diagnostic a maintainer sees
    // when a run goes red for this reason, and it is otherwise never produced under test, since
    // every reporter test suppresses console output.
    StringBuilder message;
    message << "error: test '" << testKey
            << "' failed and its retry never produced a verdict, so the failure was about to go "
               "unreported; counting it now (as a failure, or an expected failure if it is on the "
               "expected-failure list). Either the retry did not run the test, or it ran and "
               "reported it ignored -- the retry's own line above says which";
    return message.produceString();
}

void TestReporter::reconcilePendingRetries()
{
    for (const auto& name : m_pendingRetryTests)
    {
        // A verdict always redeems. An ignore redeems only a deferral whose first attempt never
        // reached the test -- there is no failure for the skip to refute. Both halves are read
        // here, after consolidation, because the two facts are recorded by different
        // sub-reporters.
        const bool redeemed = m_redeemingResultTests.contains(name) ||
                              (m_ignoredTests.contains(name) && m_dispatchFailures.contains(name));
        if (redeemed)
            continue;

        if (!m_suppressConsoleOutput)
        {
            printf("%s\n", describeUnredeemedRetry(name).getBuffer());
            fflush(stdout);
        }

        // Report it as an ordinary failure so that it lands in the summary and, like any other
        // failure, is still downgraded if it is on the expected-failure list.
        addTest(name, TestResult::Fail);
    }

    m_pendingRetryTests.clear();
    m_redeemingResultTests.clear();
    m_ignoredTests.clear();

    // The dispatch-failure *names* are only read above, to decide redemption, so they are cleared
    // with everything else: leaving them would let a stale key redeem an unrelated later ignore if
    // the reporter were ever reused. The *count* deliberately survives -- outputSummary() runs
    // after this and reports it, and it is a tally of everything that happened in the run rather
    // than state to be reconciled.
    m_dispatchFailures.clear();
}

void TestReporter::noteDispatchFailure(const String& testKey)
{
    m_dispatchFailures.add(testKey);
    m_dispatchFailureCount++;
}

bool TestReporter::isExpectedFailure(const String& testKey) const
{
    return m_expectedFailureList.contains(testKey);
}

bool TestReporter::didAllSucceed() const
{
    return m_failedTestCount == 0;
}

void TestReporter::outputSummary()
{
    // Nothing here but reporting, so a suppressed reporter has nothing to do.
    if (m_suppressConsoleOutput)
        return;

    auto passCount = m_passedTestCount;
    auto rawTotal = m_totalTestCount;
    auto ignoredCount = m_ignoredTestCount;

    auto runTotal = rawTotal - ignoredCount;

    switch (m_outputMode)
    {
    default:
        {
            if (!m_totalTestCount)
            {
                printf("no tests run\n");
                fflush(stdout);
                return;
            }

            int percentPassed = 0;
            if (runTotal > 0)
            {
                percentPassed = (passCount * 100) / runTotal;
            }

            printf("\n===\n%d%% of tests passed (%d/%d)", percentPassed, passCount, runTotal);
            if (m_dispatchFailureCount)
            {
                // Reported even when a retry went on to resolve every one of them: a connection
                // dying is a fault worth seeing, and it is not attributable to whichever test was
                // in flight when it happened.
                printf(
                    ", %d test-server dispatch failure(s) -- a connection died mid-run",
                    m_dispatchFailureCount);
            }
            if (ignoredCount)
            {
                printf(", %d tests ignored", ignoredCount);
            }
            if (m_expectedFailedTestCount)
            {
                printf(", %d tests failed expectedly", m_expectedFailedTestCount);
                printf("\n===\n\n");
                printf("\npassing tests that are expected to fail:\n");
                printf("---\n");
                for (const auto& testInfo : m_testInfos)
                {
                    if (testInfo.testResult == TestResult::Pass)
                    {
                        if (isExpectedFailure(testInfo.name))
                        {
                            printf("%s\n", testInfo.name.getBuffer());
                        }
                    }
                }
                printf("---\n");
            }
            printf("\n===\n\n");
            if (m_failedTestCount)
            {
                printf("%d failing tests:\n", m_failedTestCount);
                printf("---\n");
                for (const auto& testInfo : m_testInfos)
                {
                    if (testInfo.testResult == TestResult::Fail)
                    {
                        printf("%s\n", testInfo.name.getBuffer());
                    }
                }
                printf("---\n");
            }

            // Reported unconditionally when non-zero, INCLUDING on an otherwise clean run.
            // These tests passed, so nothing above mentions them; without this block a run
            // that lost fifteen servers is typographically identical to one that lost none.
            if (m_testServerLossCount)
            {
                // "recovered", not "passed": the retry only proves an RPC came back from a
                // fresh server. The test's own verdict is decided afterwards and can still
                // be a failure, so a name here may legitimately appear in the failing list
                // above too -- what this block asserts is that the server death was not the
                // reason.
                printf(
                    "\nwarning: %d test server loss(es); the server died under each test below "
                    "and the request succeeded on a freshly spawned one, so the loss was the "
                    "server's doing and not the test's:\n",
                    m_testServerLossCount);
                printf("---\n");
                for (const auto& name : m_testServerLossTests)
                {
                    printf("%s\n", name.getBuffer());
                }
                printf("---\n");
            }

            // Same contract as the loss block above, separate because the two rates move
            // independently.
            if (m_testServerProtocolErrorCount)
            {
                printf(
                    "\nwarning: %d test server protocol error(s); the server returned a reply "
                    "the client could not parse under each test below and the request "
                    "succeeded on a freshly spawned one, so the malformed reply was the "
                    "server's doing and not the test's:\n",
                    m_testServerProtocolErrorCount);
                printf("---\n");
                for (const auto& name : m_testServerProtocolErrorTests)
                {
                    printf("%s\n", name.getBuffer());
                }
                printf("---\n");
            }

            break;
        }

    case TestOutputMode::XUnit:
        {
            // xUnit 1.0 format

            printf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            printf(
                "<testsuites tests=\"%d\" failures=\"%d\" disabled=\"%d\" errors=\"0\" "
                "name=\"AllTests\">\n",
                m_totalTestCount,
                m_failedTestCount,
                m_ignoredTestCount);
            printf(
                "  <testsuite name=\"all\" tests=\"%d\" failures=\"%d\" disabled=\"%d\" "
                "errors=\"0\" time=\"0\">\n",
                m_totalTestCount,
                m_failedTestCount,
                m_ignoredTestCount);

            for (const auto& testInfo : m_testInfos)
            {
                const int numFailed = (testInfo.testResult == TestResult::Fail);
                const int numIgnored = (testInfo.testResult == TestResult::Ignored);
                // int numPassed = (testInfo.testResult == TestResult::ePass);

                if (testInfo.testResult == TestResult::Pass)
                {
                    printf(
                        "    <testcase name=\"%s\" status=\"run\"/>\n",
                        testInfo.name.getBuffer());
                }
                else
                {
                    printf(
                        "    <testcase name=\"%s\" status=\"run\">\n",
                        testInfo.name.getBuffer());
                    switch (testInfo.testResult)
                    {
                    case TestResult::Fail:
                        {
                            StringBuilder buf;
                            appendXmlEncode(testInfo.message, buf);

                            printf("      <error>\n");
                            printf("%s", buf.getBuffer());
                            printf("      </error>\n");
                            break;
                        }
                    case TestResult::Ignored:
                        {
                            printf("      <skip>Ignored</skip>\n");
                            break;
                        }
                    default:
                        break;
                    }
                    printf("    </testcase>\n");
                }
            }

            printf("  </testsuite>\n");
            printf("</testSuites>\n");
            break;
        }
    case TestOutputMode::XUnit2:
        {
            // https://xunit.github.io/docs/format-xml-v2
            SLANG_ASSERT("Not currently supported");
            break;
        }
    case TestOutputMode::TeamCity:
        {
            // Don't output a summary
            break;
        }
    }

    if (isTestTimingDiagnosticEnabled())
    {
        _outputTimingSummary();
    }
}

void TestReporter::startSuite(const String& name)
{
    m_suiteStack.add(name);

    if (m_suppressConsoleOutput)
        return;

    switch (m_outputMode)
    {
    case TestOutputMode::TeamCity:
        {
            if (!m_isSubReporter)
            {
                StringBuilder escapedSuiteName;
                _appendEncodedTeamCityString(name.getUnownedSlice(), escapedSuiteName);
                printf("##teamcity[testSuiteStarted name='%s']\n", escapedSuiteName.begin());
            }
            break;
        }
    default:
        break;
    }
}

void TestReporter::endSuite()
{
    SLANG_ASSERT(m_suiteStack.getCount());

    // Gate only the reporting: the stack still has to unwind below.
    if (m_suppressConsoleOutput)
    {
        m_suiteStack.removeLast();
        return;
    }

    switch (m_outputMode)
    {
    case TestOutputMode::TeamCity:
        {
            if (!m_isSubReporter)
            {
                const String& name = m_suiteStack.getLast();
                StringBuilder escapedSuiteName;
                _appendEncodedTeamCityString(name.getUnownedSlice(), escapedSuiteName);
                printf("##teamcity[testSuiteFinished name='%s']\n", escapedSuiteName.begin());
            }
            break;
        }
    default:
        break;
    }

    m_suiteStack.removeLast();
}

TestResult TestReporter::adjustResult(UnownedStringSlice testName, TestResult result)
{
    if (result == TestResult::Fail && isExpectedFailure(testName))
        result = TestResult::ExpectedFail;
    return result;
}
