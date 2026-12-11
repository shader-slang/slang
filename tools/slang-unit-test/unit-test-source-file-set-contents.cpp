// unit-test-source-file-set-contents.cpp

#include "compiler-core/slang-source-loc.h"
#include "core/slang-blob.h"
#include "core/slang-crypto.h"
#include "core/slang-string.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

static SHA1::Digest _computeDigest(const String& content)
{
    return SHA1::compute(content.getBuffer(), size_t(content.getLength()));
}

// SourceFile caches the digest and the line break offsets of its content. Both must be derived
// from the contents that were set last, including when they were queried before any contents
// were set (a SourceFile can be created with only a size and receive its contents later).
SLANG_UNIT_TEST(sourceFileSetContentsResetsCaches, NoRenderApi)
{
    SLANG_UNUSED(unitTestContext);

    SourceManager sourceManager;
    sourceManager.initialize(nullptr, nullptr);

    // The digest queried before the contents are set must not outlive setContents().
    {
        const String content = "abc\ndef";
        SourceFile* sourceFile =
            sourceManager.createSourceFileWithSize(PathInfo::makeUnknown(), content.getLength());
        SHA1::Digest emptyDigest = sourceFile->getDigest();
        SLANG_CHECK(emptyDigest != _computeDigest(content));

        sourceFile->setContents(content);
        SLANG_CHECK(sourceFile->getDigest() == _computeDigest(content));
    }

    // The digest and the line break offsets must follow replaced contents. setContents() asserts
    // that the new blob has the size the file currently reports, so the new contents have the same
    // size as the old ones (UTF-8 without a BOM keeps the raw size).
    {
        const String first = "ab\ncd\ne";
        const String second = "abcde\nf";
        SLANG_CHECK(first.getLength() == second.getLength());

        SourceFile* sourceFile =
            sourceManager.createSourceFileWithString(PathInfo::makeUnknown(), first);
        SLANG_CHECK(sourceFile->getDigest() == _computeDigest(first));
        SLANG_CHECK(sourceFile->getLineBreakOffsets().getCount() == 3);
        SLANG_CHECK(sourceFile->calcLineIndexFromOffset(4) == 1);

        sourceFile->setContents(second);
        SLANG_CHECK(sourceFile->getDigest() == _computeDigest(second));
        const auto& offsets = sourceFile->getLineBreakOffsets();
        SLANG_CHECK(offsets.getCount() == 2);
        if (offsets.getCount() == 2)
        {
            SLANG_CHECK(offsets[0] == 0);
            SLANG_CHECK(offsets[1] == 6);
        }
        SLANG_CHECK(sourceFile->calcLineIndexFromOffset(4) == 0);
        SLANG_CHECK(sourceFile->calcLineIndexFromOffset(6) == 1);
    }
}

SLANG_UNIT_TEST(sourceFileProvidesEndGuard, NoRenderApi)
{
    SLANG_UNUSED(unitTestContext);

    SourceManager sourceManager;
    sourceManager.initialize(nullptr, nullptr);

    const auto path = PathInfo::makeUnknown();
    auto* sizeOnly = sourceManager.createSourceFileWithSize(path, 8);
    SLANG_CHECK(!sizeOnly->hasContent());
    SLANG_CHECK_ABORT(sizeOnly->getContent().getLength() == 0);
    SLANG_CHECK_ABORT(sizeOnly->getContent().begin() != nullptr);
    SLANG_CHECK(*sizeOnly->getContent().end() == '\0');

    // The byte following the advertised input belongs to the caller.
    const char input[] = "guard!";
    const size_t inputSize = sizeof(input) - 2;
    auto unpadded = UnownedRawBlob::create(input, inputSize);
    auto* copied = sourceManager.createSourceFileWithBlob(path, unpadded);
    SLANG_CHECK_ABORT(copied->getContent() == "guard");
    SLANG_CHECK(*copied->getContent().end() == '\0');

    auto padded = RawBlob::create(input, inputSize);
    SLANG_CHECK_ABORT(padded);
    auto* shared = sourceManager.createSourceFileWithBlob(path, padded);
    SLANG_CHECK(shared->getContentBlob() == padded.get());

    // A zero in spare list capacity does not certify an end guard.
    List<uint8_t> bytes = {'g', 'u', 'a', 'r', 'd', 0};
    bytes.setCount(5);
    auto listBlob = ListBlob::moveCreate(bytes);
    auto* copiedList = sourceManager.createSourceFileWithBlob(path, listBlob);
    SLANG_CHECK_ABORT(copiedList->getContent() == "guard");
    SLANG_CHECK_ABORT(copiedList->getContentBlob() != listBlob.get());
    SLANG_CHECK(*copiedList->getContent().end() == '\0');
}

SLANG_UNIT_TEST(sourceFileDecodedEndGuardPreservesZeroBytes, NoRenderApi)
{
    SLANG_UNUSED(unitTestContext);

    SourceManager sourceManager;
    sourceManager.initialize(nullptr, nullptr);

    // The BOM identifies UTF-8 even with zero bytes in the input.
    const char input[] = "\xEF\xBB\xBF"
                         "before\0after\0";
    auto blob = UnownedRawBlob::create(input, sizeof(input) - 1);
    auto* file = sourceManager.createSourceFileWithBlob(PathInfo::makeUnknown(), blob);
    const auto& decoded = file->getContent();
    SLANG_CHECK_ABORT(decoded == UnownedStringSlice(input + 3, input + sizeof(input) - 1));

    // Verify the blob advertises its guard byte before reading it.
    ComPtr<ICastable> castable;
    const auto result =
        file->getContentBlob()->queryInterface(SLANG_IID_PPV_ARGS(castable.writeRef()));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result));
    SLANG_CHECK_ABORT(castable->castAs(BlobBytesWithEndGuard::getTypeGuid()) == decoded.begin());
    SLANG_CHECK(*decoded.end() == '\0');
}

/// A caller-supplied blob that exposes a C string at the start of its contents.
class BlobWithLeadingCString : public UnownedRawBlob
{
public:
    BlobWithLeadingCString(const char* bytes, size_t size)
        : UnownedRawBlob(bytes, size)
    {
    }

    SLANG_NO_THROW void* SLANG_MCALL castAs(const SlangUUID& guid) SLANG_OVERRIDE
    {
        if (guid == SlangTerminatedChars::getTypeGuid())
            return const_cast<void*>(getBufferPointer());
        return UnownedRawBlob::castAs(guid);
    }
};

SLANG_UNIT_TEST(sourceFileCopiesBlobWithoutExactEndGuard, NoRenderApi)
{
    SourceManager sourceManager;
    sourceManager.initialize(nullptr, nullptr);

    // The NUL terminates the C string, while the blob also counts four following bytes.
    const char input[] = "int a;\0tail!";
    const size_t inputSize = sizeof(input) - 2;
    ComPtr<ISlangBlob> blob(new BlobWithLeadingCString(input, inputSize));
    auto* file = sourceManager.createSourceFileWithBlob(PathInfo::makeUnknown(), blob);
    const auto& contents = file->getContent();
    SLANG_CHECK_ABORT(contents == UnownedStringSlice(input, inputSize));
    SLANG_CHECK_ABORT(file->getContentBlob() != blob.get());
    SLANG_CHECK(*contents.end() == '\0');
}
