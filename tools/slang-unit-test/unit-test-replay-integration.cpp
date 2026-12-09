#if SLANG_ENABLE_RECORD_REPLAY
// unit-test-replay-integration.cpp
// Integration tests: API calls, directory management

#include "unit-test-replay-common.h"

#include <chrono>
#include <thread>

// =============================================================================
// Integration Test: Record actual API calls and verify exact bytes
// =============================================================================

// Helper to read a TypeId byte from the stream
static TypeId readTypeIdFromStream(ReplayStream& stream)
{
    uint8_t byte = 0;
    stream.read(&byte, 1);
    return static_cast<TypeId>(byte);
}

static void writeTypeIdToStream(ReplayStream& stream, TypeId typeId)
{
    uint8_t byte = static_cast<uint8_t>(typeId);
    stream.write(&byte, 1);
}

static void writeStringBytesToStream(ReplayStream& stream, const void* data, uint32_t length)
{
    writeTypeIdToStream(stream, TypeId::String);
    stream.write(&length, sizeof(length));
    if (length > 0)
        stream.write(data, length);
}

static void writeStringToStream(ReplayStream& stream, const char* str)
{
    writeStringBytesToStream(stream, str, uint32_t(strlen(str)));
}

static void writeBlobHashToStream(ReplayStream& stream, const char* hash)
{
    writeTypeIdToStream(stream, TypeId::Blob);
    writeStringToStream(stream, hash);
}

static void checkNextReplayBlobContent(const char* expectedContent)
{
    ISlangBlob* replayedBlobRaw = nullptr;
    ctx().record(RecordFlag::Output, replayedBlobRaw);
    ComPtr<ISlangBlob> replayedBlob;
    replayedBlob.attach(replayedBlobRaw);

    size_t expectedSize = strlen(expectedContent);
    SLANG_CHECK(replayedBlob != nullptr);
    SLANG_CHECK(replayedBlob->getBufferSize() == expectedSize);
    SLANG_CHECK(memcmp(replayedBlob->getBufferPointer(), expectedContent, expectedSize) == 0);
}

static void checkNextReplayBlobRejected()
{
    ISlangBlob* replayedBlobRaw = nullptr;
    ctx().record(RecordFlag::Output, replayedBlobRaw);
    ComPtr<ISlangBlob> replayedBlob;
    replayedBlob.attach(replayedBlobRaw);

    SLANG_CHECK(replayedBlob == nullptr);
}

SLANG_UNIT_TEST(replayContextRecordFindProfileCall, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Start recording
    ctx().setMode(Mode::Record);

    // Record the creation of a global session and calling findProfile
    Slang::ComPtr<slang::IGlobalSession> globalSession;
    SlangGlobalSessionDesc desc = {};
    desc.apiVersion = 0;
    SLANG_CHECK(SLANG_SUCCEEDED(slang_createGlobalSession2(&desc, globalSession.writeRef())));
    SlangProfileID profileId = globalSession->findProfile("sm_5_0");
    SLANG_CHECK(profileId != SLANG_PROFILE_UNKNOWN);

    // Get the recorded data from DLL's context + switch to playback.
    const void* data = ctx().getStream().getData();
    size_t size = ctx().getStream().getSize();
    SLANG_CHECK(data != nullptr);
    SLANG_CHECK(size > 0);
    ctx().switchToPlayback();

    // Read / verify the creation of the global session. This is:
    // - signature (slang_createGlobalSession2)
    // - this handle (null)
    // - input descriptor
    // - output handle to new global context
    // - output success result code
    const char* signature = nullptr;
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(signature != nullptr);
    SLANG_CHECK(strcmp(signature, "slang_createGlobalSession2") == 0);
    uint64_t thisHandle = 0;
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SLANG_CHECK(thisHandle == kNullHandle);
    SlangGlobalSessionDesc globalDesc = {};
    ctx().record(RecordFlag::Input, globalDesc);
    SLANG_CHECK(globalDesc.apiVersion == 0);
    SLANG_CHECK(readTypeIdFromStream(ctx().getStream()) == TypeId::ObjectHandle);
    uint64_t globalContextHandle = 0;
    ctx().getStream().read(&globalContextHandle, sizeof(globalContextHandle));
    SLANG_CHECK(globalContextHandle == kFirstValidHandle);
    SlangResult globalContextResult;
    ctx().record(RecordFlag::None, globalContextResult);

    // Read / verify the findProfile call. This is:
    // - signature: GlobalSessionProxy::findProfile
    // - this handle (the handle of the global session)
    // - input profile name ("sm_5_0")
    // - output profileId
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(strcmp(signature, "GlobalSessionProxy::findProfile") == 0);
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SLANG_CHECK(thisHandle >= kFirstValidHandle); // Should be a valid handle
    const char* profileName = nullptr;
    ctx().record(RecordFlag::Input, profileName);
    SLANG_CHECK(profileName != nullptr);
    SLANG_CHECK(strcmp(profileName, "sm_5_0") == 0);
    int32_t returnedProfileId = 0;
    ctx().record(RecordFlag::None, returnedProfileId);
    SLANG_CHECK(returnedProfileId == static_cast<int32_t>(profileId));

    // Should have consumed all data
    SLANG_CHECK(ctx().getStream().atEnd());

    // Stop playback (or replay mechanism will still be running during cleanup)
    ctx().disable();
}

SLANG_UNIT_TEST(replayContextRecordCreateSessionCall, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Start recording
    ctx().setMode(Mode::Record);

    // Create a global session
    Slang::ComPtr<slang::IGlobalSession> globalSession;
    SlangGlobalSessionDesc globalDesc = {};
    globalDesc.apiVersion = 0;
    SLANG_CHECK(SLANG_SUCCEEDED(slang_createGlobalSession2(&globalDesc, globalSession.writeRef())));

    // Create a session
    slang::SessionDesc sessionDesc = {};
    Slang::ComPtr<slang::ISession> session;
    SLANG_CHECK(SLANG_SUCCEEDED(globalSession->createSession(sessionDesc, session.writeRef())));

    // Get the recorded data from DLL's context + switch to playback.
    const void* data = ctx().getStream().getData();
    size_t size = ctx().getStream().getSize();
    SLANG_CHECK(data != nullptr);
    SLANG_CHECK(size > 0);
    ctx().switchToPlayback();

    // Read / verify the creation of the global session. This is:
    // - signature (slang_createGlobalSession2)
    // - this handle (NULL)
    // - input descriptor
    // - output handle to new global context
    // - output success result code
    const char* signature = nullptr;
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(signature != nullptr);
    SLANG_CHECK(strcmp(signature, "slang_createGlobalSession2") == 0);
    uint64_t thisHandle = 0;
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SLANG_CHECK(thisHandle == kNullHandle);
    SlangGlobalSessionDesc readGlobalDesc = {};
    ctx().record(RecordFlag::Input, readGlobalDesc);
    SLANG_CHECK(readGlobalDesc.apiVersion == 0);
    SLANG_CHECK(readTypeIdFromStream(ctx().getStream()) == TypeId::ObjectHandle);
    uint64_t globalContextHandle = 0;
    ctx().getStream().read(&globalContextHandle, sizeof(globalContextHandle));
    SLANG_CHECK(globalContextHandle == kFirstValidHandle);
    SlangResult globalContextResult;
    ctx().record(RecordFlag::None, globalContextResult);

    // Read / verify the createSession call. This is:
    // - signature: GlobalSessionProxy::createSession
    // - this handle (the handle of the global session)
    // - SessionDesc (complex struct)
    // - file system handle
    // - output session handle
    // - return value (SlangResult)
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(signature != nullptr);
    SLANG_CHECK(strstr(signature, "createSession") != nullptr);
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SLANG_CHECK(thisHandle == kFirstValidHandle);
    SLANG_CHECK(thisHandle == globalContextHandle); // Should be the global session
    slang::SessionDesc readDesc = {};
    ctx().record(RecordFlag::Input, readDesc);
    SLANG_CHECK(readDesc.targetCount == 0);
    SLANG_CHECK(readDesc.searchPathCount == 0);
    SLANG_CHECK(readTypeIdFromStream(ctx().getStream()) == TypeId::UInt64);
    uint64_t fileSystemHandle = 0;
    ctx().getStream().read(&fileSystemHandle, sizeof(fileSystemHandle));
    SLANG_CHECK(fileSystemHandle == kDefaultFileSystemHandle); // NULL file system
    SLANG_CHECK(readTypeIdFromStream(ctx().getStream()) == TypeId::ObjectHandle);
    uint64_t sessionHandle = 0;
    ctx().getStream().read(&sessionHandle, sizeof(sessionHandle));
    SLANG_CHECK(sessionHandle >= kFirstValidHandle);
    SLANG_CHECK(sessionHandle != globalContextHandle); // Different object from global session
    SlangResult result = 0;
    ctx().record(RecordFlag::None, result);
    SLANG_CHECK(result == SLANG_OK);

    // Should have consumed all data
    SLANG_CHECK(ctx().getStream().atEnd());

    // Stop playback (or replay mechanism will still be running during cleanup)
    ctx().disable();
}

// =============================================================================
// Replay Directory Tests
// =============================================================================

SLANG_UNIT_TEST(replayContextReplayDirectory, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Test default directory
    SLANG_CHECK(strcmp(ctx().getReplayDirectory(), ".slang-replays") == 0);

    // Test setting custom directory
    ctx().setReplayDirectory("test-replays");
    SLANG_CHECK(strcmp(ctx().getReplayDirectory(), "test-replays") == 0);

    // Test that current replay path is nullptr when not recording
    SLANG_CHECK(ctx().getCurrentReplayPath() == nullptr);

    // Restore default
    ctx().setReplayDirectory(".slang-replays");
}

SLANG_UNIT_TEST(replayContextMirrorFileCreation, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Use a replay directory that no other test or process uses
    const String replayDirectory = getTestReplayDirectory("MirrorFileCreation");
    Path::removeNonEmpty(replayDirectory);
    ctx().setReplayDirectory(replayDirectory.getBuffer());

    // Enable recording - this should create the mirror file
    ctx().setMode(Mode::Record);

    // Check that we have a current replay path
    const char* replayPath = ctx().getCurrentReplayPath();
    SLANG_CHECK(replayPath != nullptr);

    // The path should contain our test directory
    SLANG_CHECK(strstr(replayPath, replayDirectory.getBuffer()) != nullptr);

    // Record some data
    int32_t value = 42;
    ctx().record(RecordFlag::None, value);

    // Disable recording - this should close the mirror file
    ctx().disable();

    // Current replay path should be nullptr now
    SLANG_CHECK(ctx().getCurrentReplayPath() == nullptr);

    // Restore default directory
    ctx().setReplayDirectory(".slang-replays");
    Path::removeNonEmpty(replayDirectory);
}

SLANG_UNIT_TEST(replayContextLoadLatestReplay, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Use a replay directory that no other test or process uses
    const String replayDirectory = getTestReplayDirectory("LoadLatestReplay");
    Path::removeNonEmpty(replayDirectory);
    ctx().setReplayDirectory(replayDirectory.getBuffer());

    // Create a recording
    ctx().setMode(Mode::Record);

    // Record some data
    int32_t value1 = 123;
    float value2 = 3.14f;
    ctx().record(RecordFlag::None, value1);
    ctx().record(RecordFlag::None, value2);

    // Remember the replay path
    const char* firstReplayPath = ctx().getCurrentReplayPath();
    SLANG_CHECK(firstReplayPath != nullptr);
    String savedPath(firstReplayPath);

    // Disable recording
    ctx().disable();

    // Now load the latest replay
    SlangResult result = ctx().loadLatestReplay();
    SLANG_CHECK(SLANG_SUCCEEDED(result));
    SLANG_CHECK(ctx().isPlayback());

    // Read back the values
    int32_t readValue1 = 0;
    float readValue2 = 0.0f;
    ctx().record(RecordFlag::None, readValue1);
    ctx().record(RecordFlag::None, readValue2);

    SLANG_CHECK(readValue1 == 123);
    SLANG_CHECK(readValue2 == 3.14f);

    // Clean up - reset and restore default directory
    ctx().reset();
    ctx().setReplayDirectory(".slang-replays");
    Path::removeNonEmpty(replayDirectory);
}

SLANG_UNIT_TEST(replayContextFindLatestFolder, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    // Test that the timestamp sorting works correctly
    // We'll create two recordings with a small delay between them

    const String replayDirectory = getTestReplayDirectory("FindLatestFolder");
    Path::removeNonEmpty(replayDirectory);
    ctx().setReplayDirectory(replayDirectory.getBuffer());

    // First recording
    ctx().setMode(Mode::Record);
    int32_t val1 = 111;
    ctx().record(RecordFlag::None, val1);
    String firstPath(ctx().getCurrentReplayPath());
    ctx().disable();

    // Small delay to ensure different timestamp
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    // Second recording
    ctx().setMode(Mode::Record);
    int32_t val2 = 222;
    ctx().record(RecordFlag::None, val2);
    String secondPath(ctx().getCurrentReplayPath());
    ctx().disable();

    // The paths should be different
    SLANG_CHECK(firstPath != secondPath);

    // Find latest should return the second one's folder name
    String latest = ReplayContext::findLatestReplayFolder(replayDirectory.getBuffer());
    SLANG_CHECK(latest.getLength() > 0);

    // The full second path should end with the latest folder name
    SLANG_CHECK(secondPath.endsWith(latest));

    // Clean up
    ctx().reset();
    ctx().setReplayDirectory(".slang-replays");
    Path::removeNonEmpty(replayDirectory);
}

SLANG_UNIT_TEST(replayContextRejectsInvalidBlobHash, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    const char* replayDirectory = ".slang-replays-security-test";
    const char* sensitiveFileName = "sensitive-blob.bin";
    const char* sensitiveContent = "content outside the replay blob store";

    struct ValidBlobHashCase
    {
        const char* hash;
        const char* content;
    };

    ValidBlobHashCase validCases[] = {
        {"0123456789abcdef0123456789abcdef01234567", "lowercase hash content"},
        {"FEDCBA9876543210FEDCBA9876543210FEDCBA98", "uppercase hash content"},
        {"0123456789aBcDeFfedcba9876543210AbCdEf01", "mixed-case hash content"},
    };

    Path::removeNonEmpty(String(replayDirectory));
    ctx().setReplayDirectory(replayDirectory);
    ctx().setMode(Mode::Record);

    const char* replayPath = ctx().getCurrentReplayPath();
    SLANG_CHECK(replayPath != nullptr);

    String filesDir = Path::combine(String(replayPath), "files");
    SLANG_CHECK(Path::createDirectoryRecursive(filesDir));

    for (auto& validCase : validCases)
    {
        String contentPath = Path::combine(filesDir, validCase.hash);
        SLANG_CHECK(SLANG_SUCCEEDED(
            File::writeAllBytes(contentPath, validCase.content, strlen(validCase.content))));
        writeBlobHashToStream(ctx().getStream(), validCase.hash);
    }

    String replayDirectorySensitivePath = Path::combine(String(replayDirectory), sensitiveFileName);
    SLANG_CHECK(SLANG_SUCCEEDED(File::writeAllBytes(
        replayDirectorySensitivePath,
        sensitiveContent,
        strlen(sensitiveContent))));
    writeBlobHashToStream(ctx().getStream(), "../../sensitive-blob.bin");

    char thirtyNineHexChars[40];
    for (size_t i = 0; i < 39; ++i)
        thirtyNineHexChars[i] = 'a';
    thirtyNineHexChars[39] = '\0';
    writeBlobHashToStream(ctx().getStream(), thirtyNineHexChars);

    char fortyOneHexChars[42];
    for (size_t i = 0; i < 41; ++i)
        fortyOneHexChars[i] = 'a';
    fortyOneHexChars[41] = '\0';
    writeBlobHashToStream(ctx().getStream(), fortyOneHexChars);

    char fortyHexCharsWithTrailingTraversal[40 + sizeof("/../../sensitive-blob.bin")];
    for (size_t i = 0; i < 40; ++i)
        fortyHexCharsWithTrailingTraversal[i] = 'a';
    strcpy(fortyHexCharsWithTrailingTraversal + 40, "/../../sensitive-blob.bin");
    String fortyHexCharDirectory =
        Path::combine(filesDir, String("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    SLANG_CHECK(Path::createDirectoryRecursive(fortyHexCharDirectory));
    String replayPathSensitivePath = Path::combine(String(replayPath), sensitiveFileName);
    SLANG_CHECK(SLANG_SUCCEEDED(
        File::writeAllBytes(replayPathSensitivePath, sensitiveContent, strlen(sensitiveContent))));
    writeBlobHashToStream(ctx().getStream(), fortyHexCharsWithTrailingTraversal);

    char nonHexAtStart[41];
    for (size_t i = 0; i < 40; ++i)
        nonHexAtStart[i] = 'a';
    nonHexAtStart[0] = 'g';
    nonHexAtStart[40] = '\0';
    writeBlobHashToStream(ctx().getStream(), nonHexAtStart);

    char nonHexAtEnd[41];
    for (size_t i = 0; i < 40; ++i)
        nonHexAtEnd[i] = 'a';
    nonHexAtEnd[39] = 'g';
    nonHexAtEnd[40] = '\0';
    writeBlobHashToStream(ctx().getStream(), nonHexAtEnd);

    char nonHexUppercase[41];
    for (size_t i = 0; i < 40; ++i)
        nonHexUppercase[i] = 'a';
    nonHexUppercase[10] = 'G';
    nonHexUppercase[40] = '\0';
    writeBlobHashToStream(ctx().getStream(), nonHexUppercase);

    char highBitByteHash[41];
    for (size_t i = 0; i < 40; ++i)
        highBitByteHash[i] = 'a';
    highBitByteHash[20] = char(0xC3);
    highBitByteHash[40] = '\0';
    writeBlobHashToStream(ctx().getStream(), highBitByteHash);

    char embeddedNullHash[40];
    for (size_t i = 0; i < 40; ++i)
        embeddedNullHash[i] = 'a';
    embeddedNullHash[20] = '\0';
    writeTypeIdToStream(ctx().getStream(), TypeId::Blob);
    writeStringBytesToStream(
        ctx().getStream(),
        embeddedNullHash,
        uint32_t(sizeof(embeddedNullHash)));

    writeBlobHashToStream(ctx().getStream(), "");
    writeBlobHashToStream(ctx().getStream(), "..\\..\\sensitive-blob.bin");

    ctx().switchToPlayback();

    for (auto& validCase : validCases)
        checkNextReplayBlobContent(validCase.content);

    checkNextReplayBlobRejected(); // Non-hex traversal at index 0.
    checkNextReplayBlobRejected(); // 39 hex characters.
    checkNextReplayBlobRejected(); // 41 hex characters.
    checkNextReplayBlobRejected(); // 40 hex characters with trailing traversal.
    checkNextReplayBlobRejected(); // Non-hex at index 0.
    checkNextReplayBlobRejected(); // Non-hex at index 39.
    checkNextReplayBlobRejected(); // Uppercase non-hex at index 10.
    checkNextReplayBlobRejected(); // High-bit byte at index 20.
    checkNextReplayBlobRejected(); // Embedded null at index 20.
    checkNextReplayBlobRejected(); // Empty hash.
    checkNextReplayBlobRejected(); // Windows-style traversal.
    SLANG_CHECK(ctx().getStream().atEnd());

    ctx().reset();
    Path::removeNonEmpty(String(replayDirectory));
    ctx().setReplayDirectory(".slang-replays");
}

// =============================================================================
// getSessionDescDigest: stream verification
// Verify the recorded stream contains the expected signature and SessionDesc.
// =============================================================================

SLANG_UNIT_TEST(replayContextRecordGetSessionDescDigestCall, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    ctx().setMode(Mode::Record);

    Slang::ComPtr<slang::IGlobalSession> globalSession;
    SlangGlobalSessionDesc globalDesc = {};
    globalDesc.apiVersion = 0;
    SLANG_CHECK(SLANG_SUCCEEDED(slang_createGlobalSession2(&globalDesc, globalSession.writeRef())));

    slang::SessionDesc sessionDesc = {};
    Slang::ComPtr<ISlangBlob> digestBlob;
    SlangResult digestResult =
        globalSession->getSessionDescDigest(&sessionDesc, digestBlob.writeRef());
    SLANG_CHECK(SLANG_SUCCEEDED(digestResult));
    SLANG_CHECK(digestBlob != nullptr);

    ctx().switchToPlayback();

    // Skip past the slang_createGlobalSession2 call:
    // signature + this handle + global desc + output handle + result
    const char* signature = nullptr;
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(signature != nullptr);
    SLANG_CHECK(strcmp(signature, "slang_createGlobalSession2") == 0);
    uint64_t thisHandle = 0;
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SlangGlobalSessionDesc readGlobalDesc = {};
    ctx().record(RecordFlag::Input, readGlobalDesc);
    SLANG_CHECK(readTypeIdFromStream(ctx().getStream()) == TypeId::ObjectHandle);
    uint64_t globalContextHandle = 0;
    ctx().getStream().read(&globalContextHandle, sizeof(globalContextHandle));
    SlangResult createResult;
    ctx().record(RecordFlag::None, createResult);

    // Now read the getSessionDescDigest call:
    // - signature
    // - this handle
    // - input SessionDesc
    // - output blob (hash)
    // - return value
    ctx().record(RecordFlag::Input, signature);
    SLANG_CHECK(signature != nullptr);
    SLANG_CHECK(strstr(signature, "getSessionDescDigest") != nullptr);
    ctx().recordHandle(RecordFlag::Input, thisHandle);
    SLANG_CHECK(thisHandle == globalContextHandle);
    slang::SessionDesc readDesc = {};
    ctx().record(RecordFlag::Input, readDesc);
    SLANG_CHECK(readDesc.targetCount == sessionDesc.targetCount);
    SLANG_CHECK(readDesc.searchPathCount == sessionDesc.searchPathCount);

    // Read output blob (recorded as content hash). recordBlobByHash detaches
    // a new ComPtr into the raw pointer during playback, so we need to adopt
    // ownership to avoid leaking the blob.
    ISlangBlob* readBlobRaw = nullptr;
    ctx().record(RecordFlag::Output, readBlobRaw);
    Slang::ComPtr<ISlangBlob> readBlob;
    readBlob.attach(readBlobRaw);
    SLANG_CHECK(readBlob != nullptr);

    // Read return value
    SlangResult readResult;
    ctx().record(RecordFlag::None, readResult);
    SLANG_CHECK(readResult == SLANG_OK);

    SLANG_CHECK(ctx().getStream().atEnd());
    ctx().disable();
}

// =============================================================================
// getSessionDescDigest: end-to-end replay via executeAll()
// This is the test that would crash before the PREPARE_POINTER_INPUT fix,
// because callWithDefaults passes nullptr for the SessionDesc* parameter.
// =============================================================================

SLANG_UNIT_TEST(replayContextGetSessionDescDigestPlayback, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    ctx().setMode(Mode::Record);

    Slang::ComPtr<slang::IGlobalSession> globalSession;
    SlangGlobalSessionDesc globalDesc = {};
    globalDesc.apiVersion = 0;
    SLANG_CHECK(SLANG_SUCCEEDED(slang_createGlobalSession2(&globalDesc, globalSession.writeRef())));

    slang::SessionDesc sessionDesc = {};
    Slang::ComPtr<ISlangBlob> digestBlob;
    SLANG_CHECK(
        SLANG_SUCCEEDED(globalSession->getSessionDescDigest(&sessionDesc, digestBlob.writeRef())));
    SLANG_CHECK(digestBlob != nullptr);

    size_t recordedDigestSize = digestBlob->getBufferSize();
    SLANG_CHECK(recordedDigestSize > 0);

    ctx().switchToPlayback();
    SLANG_CHECK(ctx().isPlayback());

    // This calls through the proxy with default (null) arguments;
    // PREPARE_POINTER_INPUT ensures the null SessionDesc* is patched
    // to valid storage before RECORD_INPUT dereferences it.
    ctx().executeAll();

    // Confirm the whole recorded stream was consumed. A partial replay
    // (e.g. getSessionDescDigest silently skipped) would otherwise go unnoticed.
    SLANG_CHECK(ctx().getStream().atEnd());

    ctx().disable();
}

// =============================================================================
// getDownstreamCompilerPath: end-to-end record -> replay via executeAll().
// Records several getDownstreamCompilerPath queries in Record mode, switches to Playback, and lets
// executeAll() re-dispatch each recorded call through its registered handler
// (REPLAY_REGISTER(GlobalSessionProxy, getDownstreamCompilerPath)). On playback the recorded inputs
// drive the calls and each ISlangBlob* path output is reconstructed from its recorded content hash,
// so the whole stream is consumed. A partial replay (a call silently skipped) would leave bytes and
// fail the atEnd() check -- that consumption check is the test's guaranteed assertion.
//
// The queries deliberately span a range of pass-through inputs so the round-trip replays more than
// the single glslang query, and may record different runner-dependent outcomes:
//   - SLANG_PASS_THROUGH_NONE is rejected at the public boundary -> SLANG_E_NOT_FOUND, no blob.
//     This is deterministic on every runner, so it is asserted directly.
//   - glslang / NVRTC (shared-library) and clang (executable-based command-line) resolve
//     differently depending on what is installed on the runner: SLANG_OK with a path blob,
//     SLANG_E_NOT_AVAILABLE (loaded, no recoverable shared-library path), or SLANG_E_NOT_FOUND (not
//     loaded). Rather than require a particular outcome, we assert the API contract for whichever
//     one occurs -- the result is one of those three codes, SLANG_OK carries a non-null blob, and
//     any failure leaves the blob null -- so the added coverage is deterministic without depending
//     on a given compiler being present.
// =============================================================================

SLANG_UNIT_TEST(replayContextGetDownstreamCompilerPathPlayback, NoRenderApi)
{
    REPLAY_TEST;
    SLANG_UNUSED(unitTestContext);

    ctx().setMode(Mode::Record);

    Slang::ComPtr<slang::IGlobalSession> globalSession;
    SlangGlobalSessionDesc globalDesc = {};
    globalDesc.apiVersion = 0;
    SLANG_CHECK(SLANG_SUCCEEDED(slang_createGlobalSession2(&globalDesc, globalSession.writeRef())));

    // SLANG_PASS_THROUGH_NONE (like any out-of-range value) is rejected at the public boundary and
    // returns SLANG_E_NOT_FOUND with no blob. This outcome is deterministic on every runner, so we
    // assert it directly; it also gives the round-trip a recorded call whose no-blob failure output
    // must replay.
    Slang::ComPtr<ISlangBlob> noneBlob;
    SLANG_CHECK(
        globalSession->getDownstreamCompilerPath(SLANG_PASS_THROUGH_NONE, noneBlob.writeRef()) ==
        SLANG_E_NOT_FOUND);
    SLANG_CHECK(noneBlob == nullptr);

    // Record queries for a shared-library compiler (glslang, NVRTC) and an executable-based
    // command-line compiler (clang). Which result each produces depends on what is installed on the
    // runner, so instead of requiring a specific code we fail loudly on anything outside the
    // contract and assert the outPath contract for whichever outcome occurs: the result is one of
    // exactly SLANG_OK / SLANG_E_NOT_FOUND / SLANG_E_NOT_AVAILABLE, SLANG_OK carries a non-null
    // path blob, and any failure leaves the blob null. Recording several distinct pass-throughs
    // broadens the range of pass-through inputs the round-trip below replays -- and may exercise
    // different runner-dependent outcomes -- beyond the single glslang query this test used to
    // make.
    static const SlangPassThrough kRunnerDependentPassThroughs[] = {
        SLANG_PASS_THROUGH_GLSLANG,
        SLANG_PASS_THROUGH_NVRTC,
        SLANG_PASS_THROUGH_CLANG,
    };
    for (SlangPassThrough passThrough : kRunnerDependentPassThroughs)
    {
        Slang::ComPtr<ISlangBlob> pathBlob;
        SlangResult pathResult =
            globalSession->getDownstreamCompilerPath(passThrough, pathBlob.writeRef());
        SLANG_CHECK(
            pathResult == SLANG_OK || pathResult == SLANG_E_NOT_FOUND ||
            pathResult == SLANG_E_NOT_AVAILABLE);
        if (pathResult == SLANG_OK)
        {
            SLANG_CHECK(pathBlob != nullptr);
        }
        else
        {
            SLANG_CHECK(pathBlob == nullptr);
        }
    }

    ctx().switchToPlayback();
    SLANG_CHECK(ctx().isPlayback());

    // Re-dispatch every recorded call (slang_createGlobalSession2 then the
    // getDownstreamCompilerPath queries) through the registered replay handlers. On playback each
    // recorded output slot is consumed from the stream -- a resolved path blob is reconstructed
    // from its recorded content hash, and a failed call consumes its (empty) output slot.
    ctx().executeAll();

    // The whole recorded stream must be consumed; a single silently-skipped
    // getDownstreamCompilerPath call would leave bytes here.
    SLANG_CHECK(ctx().getStream().atEnd());

    ctx().disable();
}
#endif // SLANG_ENABLE_RECORD_REPLAY
