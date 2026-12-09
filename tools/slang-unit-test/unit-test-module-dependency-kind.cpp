// unit-test-module-dependency-kind.cpp
//
// Tests for IModule::getDependencyKind: each entry in a module's file dependency list is
// classified as the module's own source file, a file pulled in by `#include`, or a file folded
// in from an imported module; the classification survives serialization into a `.slang-module`
// and loading the module back from that binary, and a binary written before dependency-kind
// tracking (no kinds chunk) reports every entry as Unknown.

#include "core/slang-memory-file-system.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "slang/slang-entry-point.h"
#include "unit-test/slang-unit-test.h"

#include <string.h>

using namespace Slang;

namespace
{

/// Returns the index of the dependency whose path ends with `suffix`, or -1 when no
/// dependency path matches.
SlangInt32 findDependency(slang::IModule* module, const char* suffix)
{
    for (SlangInt32 i = 0; i < module->getDependencyFileCount(); i++)
    {
        if (auto path = module->getDependencyFilePath(i))
        {
            if (UnownedStringSlice(path).endsWith(suffix))
                return i;
        }
    }
    return -1;
}

/// Checks that `module` lists exactly its own source, one included file and one imported
/// module's file, each classified with the matching dependency kind.
void checkDependencyKinds(slang::IModule* module)
{
    SLANG_CHECK(module->getDependencyFileCount() == 3);

    SlangInt32 own = findDependency(module, "main.slang");
    SlangInt32 included = findDependency(module, "inc.slang");
    SlangInt32 imported = findDependency(module, "other.slang");
    SLANG_CHECK(own != -1);
    SLANG_CHECK(included != -1);
    SLANG_CHECK(imported != -1);
    if (own == -1 || included == -1 || imported == -1)
        return;

    SLANG_CHECK(module->getDependencyKind(own) == slang::DependencyKind::OwnSource);
    SLANG_CHECK(module->getDependencyKind(included) == slang::DependencyKind::IncludedFile);
    SLANG_CHECK(module->getDependencyKind(imported) == slang::DependencyKind::ImportedModule);
}

SlangResult saveSources(ISlangMutableFileSystem* fs, const char* mainSource)
{
    const char* includeSource = "public int incValue() { return 1; }\n";
    const char* otherSource = "public int otherValue() { return 2; }\n";
    SLANG_RETURN_ON_FAIL(fs->saveFile("main.slang", mainSource, strlen(mainSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("inc.slang", includeSource, strlen(includeSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("other.slang", otherSource, strlen(otherSource)));
    return SLANG_OK;
}

SlangResult createSession(
    slang::IGlobalSession* globalSession,
    ISlangMutableFileSystem* fs,
    ComPtr<slang::ISession>& outSession)
{
    slang::CompilerOptionEntry useUpToDateBinaryModule = {};
    useUpToDateBinaryModule.name = slang::CompilerOptionName::UseUpToDateBinaryModule;
    useUpToDateBinaryModule.value.kind = slang::CompilerOptionValueKind::Int;
    useUpToDateBinaryModule.value.intValue0 = 1;

    slang::SessionDesc sessionDesc = {};
    sessionDesc.fileSystem = fs;
    sessionDesc.compilerOptionEntries = &useUpToDateBinaryModule;
    sessionDesc.compilerOptionEntryCount = 1;
    return globalSession->createSession(sessionDesc, outSession.writeRef());
}

} // namespace

SLANG_UNIT_TEST(moduleDependencyKind, NoRenderApi)
{
    const char* mainSource = "#include \"inc.slang\"\n"
                             "import other;\n"
                             "public int mainValue() { return incValue() + otherValue(); }\n"
                             "[shader(\"compute\")]\n"
                             "[numthreads(1, 1, 1)]\n"
                             "void computeMain<int N>() {}\n";

    ComPtr<ISlangMutableFileSystem> fs(new MemoryFileSystem());
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(saveSources(fs, mainSource)));

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;

    ComPtr<slang::IBlob> serialized;
    {
        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(createSession(globalSession, fs, session)));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);

        checkDependencyKinds(module);

        // An out-of-range index on the query API reports Unknown rather than reading
        // out of bounds.
        SLANG_CHECK(module->getDependencyKind(-1) == slang::DependencyKind::Unknown);
        SLANG_CHECK(
            module->getDependencyKind(module->getDependencyFileCount()) ==
            slang::DependencyKind::Unknown);

        // The internal component types built over the module expose the same per-index
        // kinds: the entry point delegates to its module, and the composite and the
        // specialized component aggregate them unchanged.
        ComPtr<slang::IEntryPoint> entryPoint;
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));
        SLANG_CHECK(
            static_cast<EntryPoint*>(entryPoint.get())->getFileDependencyKind(0) ==
            module->getDependencyKind(0));

        slang::IComponentType* components[] = {module, entryPoint};
        ComPtr<slang::IComponentType> composite;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(session->createCompositeComponentType(
            components,
            SLANG_COUNT_OF(components),
            composite.writeRef(),
            diagnostics.writeRef())));
        SLANG_CHECK(
            static_cast<ComponentType*>(composite.get())->getFileDependencies().getCount() == 3);
        for (Index i = 0; i < 3; i++)
        {
            SLANG_CHECK(
                static_cast<ComponentType*>(composite.get())->getFileDependencyKind(i) ==
                module->getDependencyKind(i));
        }

        ComPtr<slang::IComponentType> specialized;
        slang::SpecializationArg specializationArgs[] = {slang::SpecializationArg::fromExpr("4")};
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(entryPoint->specialize(
            specializationArgs,
            1,
            specialized.writeRef(),
            diagnostics.writeRef())));
        SLANG_CHECK(
            static_cast<ComponentType*>(specialized.get())->getFileDependencies().getCount() == 3);
        for (Index i = 0; i < 3; i++)
        {
            SLANG_CHECK(
                static_cast<ComponentType*>(specialized.get())->getFileDependencyKind(i) ==
                module->getDependencyKind(i));
        }

        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(module->serialize(serialized.writeRef())));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(fs->saveFile(
            "main.slang-module",
            serialized->getBufferPointer(),
            serialized->getBufferSize())));
    }

    // A new session over the same file system loads the saved binary module. The kinds recorded
    // when the module was compiled from source must round-trip through the binary.
    {
        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(createSession(globalSession, fs, session)));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);
        SLANG_CHECK_ABORT(UnownedStringSlice(module->getFilePath()).endsWith(".slang-module"));

        checkDependencyKinds(module);
    }

    // A binary that carries no kinds chunk — every cache written before dependency-kind
    // tracking — loads with all kinds Unknown. Simulate such a binary by renaming the 'fdkn'
    // chunk header in a copy of the serialized blob: the reader finds no kinds chunk while all
    // RIFF sizes and offsets stay valid.
    {
        List<uint8_t> bytes;
        bytes.setCount(serialized->getBufferSize());
        memcpy(bytes.getBuffer(), serialized->getBufferPointer(), serialized->getBufferSize());

        // The chunk header is the FourCC followed by the little-endian payload size (3).
        const char header[] = {'f', 'd', 'k', 'n', '\x03', '\0', '\0', '\0'};
        Index foundAt = -1;
        for (Index i = 0; i + 8 <= bytes.getCount(); i++)
        {
            if (memcmp(bytes.getBuffer() + i, header, 8) == 0)
            {
                SLANG_CHECK(foundAt == -1);
                foundAt = i;
            }
        }
        SLANG_CHECK_ABORT(foundAt != -1);
        bytes[foundAt] = 'x';
        bytes[foundAt + 1] = 'x';

        ComPtr<ISlangMutableFileSystem> legacyFs(new MemoryFileSystem());
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(saveSources(legacyFs, mainSource)));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            legacyFs->saveFile("main.slang-module", bytes.getBuffer(), bytes.getCount())));

        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(createSession(globalSession, legacyFs, session)));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);
        SLANG_CHECK_ABORT(UnownedStringSlice(module->getFilePath()).endsWith(".slang-module"));

        SLANG_CHECK(module->getDependencyFileCount() == 3);
        for (SlangInt32 i = 0; i < module->getDependencyFileCount(); i++)
        {
            SLANG_CHECK(module->getDependencyKind(i) == slang::DependencyKind::Unknown);
        }
    }
}
