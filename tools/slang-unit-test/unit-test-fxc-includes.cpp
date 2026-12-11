// FXC must resolve a nested include from the file that contains it. The file system
// returns unguarded buffers, so FXC receives a different address from the copy Slang can lex.

#include "core/slang-blob.h"
#include "core/slang-memory-file-system.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

/// Returns a fresh allocation containing only the file's counted bytes on each load.
class UnguardedFileSystem : public MemoryFileSystem
{
public:
    SLANG_NO_THROW SlangResult SLANG_MCALL loadFile(const char* path, ISlangBlob** outBlob) override
    {
        ComPtr<ISlangBlob> contents;
        SLANG_RETURN_ON_FAIL(MemoryFileSystem::loadFile(path, contents.writeRef()));

        ScopedAllocation bytes;
        const size_t size = contents->getBufferSize();
        if (size && !bytes.set(contents->getBufferPointer(), size))
            return SLANG_E_OUT_OF_MEMORY;
        *outBlob = RawBlob::moveCreate(bytes).detach();
        return SLANG_OK;
    }
};

} // namespace

SLANG_UNIT_TEST(fxcResolvesNestedIncludeFromUnguardedBuffer, NoRenderApi)
{
    auto globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_FXC)))
    {
        SLANG_IGNORE_TEST;
    }

    ComPtr<ISlangMutableFileSystem> fileSystem(new UnguardedFileSystem);
    const char parent[] = "#include \"empty.h\"\n#include \"value.h\"\n";
    const char value[] = "#define VALUE float4(1, 0, 0, 1)\n";
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(fileSystem->createDirectory("nested")));
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(fileSystem->saveFile("nested/parent.h", parent, sizeof(parent) - 1)));
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(fileSystem->saveFile("nested/value.h", value, sizeof(value) - 1)));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(fileSystem->saveFile("nested/empty.h", "", 0)));

    SLANG_ALLOW_DEPRECATED_BEGIN
    ComPtr<slang::ICompileRequest> request;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(globalSession->createCompileRequest(request.writeRef())));
    request->setFileSystem(fileSystem);
    request->setPassThrough(SLANG_PASS_THROUGH_FXC);
    const int target = request->addCodeGenTarget(SLANG_DXBC);
    request->setTargetProfile(target, globalSession->findProfile("ps_5_0"));
    const int translationUnit = request->addTranslationUnit(SLANG_SOURCE_LANGUAGE_HLSL, "main");
    request->addTranslationUnitSourceString(
        translationUnit,
        "main.hlsl",
        "#include \"nested/parent.h\"\nfloat4 main() : SV_Target { return VALUE; }\n");
    const int entryPoint = request->addEntryPoint(translationUnit, "main", SLANG_STAGE_FRAGMENT);
    if (SLANG_FAILED(request->compile()))
    {
        getTestReporter()
            ->addResultWithLocation(false, request->getDiagnosticOutput(), __FILE__, __LINE__);
        return;
    }
    ComPtr<ISlangBlob> code;
    SLANG_CHECK(
        SLANG_SUCCEEDED(request->getEntryPointCodeBlob(entryPoint, target, code.writeRef())));
    SLANG_ALLOW_DEPRECATED_END
}
