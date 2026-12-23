// unit-test-module-dependency-kind.cpp
//
// Tests for IModule::getDependencyKind: each entry in a module's file dependency list is
// classified as the module's own source file, a file pulled in by `#include` or `__include`,
// or a file folded in from an imported module; the classification survives serialization into
// a `.slang-module` and loading the module back from that binary, and a binary written before
// dependency-kind tracking (no kinds chunk) reports every entry as Unknown.

#include "core/slang-memory-file-system.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "slang/slang-entry-point.h"
#include "unit-test/slang-unit-test.h"

#include <string.h>

using namespace Slang;

namespace
{

// The fixture: main.slang has its own source, a `#include`, a semantic `__include`, and an
// `import`. other.slang also includes inc.slang, so inc.slang is reachable by two routes —
// the direct include is recorded during preprocessing, before the import fold, and the
// first-recorded-kind-wins rule keeps it IncludedFile.
const char* kMainSource = "module main;\n"
                          "#include \"inc.slang\"\n"
                          "__include \"inc2.slang\";\n"
                          "import other;\n"
                          "public struct MainVal : IVal { public int get() { return 1; } }\n"
                          "public int mainValue() { return incValue() + otherValue(); }\n"
                          "[shader(\"compute\")]\n"
                          "[numthreads(1, 1, 1)]\n"
                          "void computeMain<T>() {}\n";
const char* kIncludeSource = "public int incValue() { return 1; }\n";
const char* kInclude2Source = "implementing main;\n"
                              "public int inc2Value() { return 3; }\n";
const char* kOtherSource = "#include \"inc.slang\"\n"
                           "public interface IVal { int get(); }\n"
                           "public struct OtherVal {}\n"
                           "public int otherValue() { return 2; }\n";
const char* kExtraSource = "public struct Extra {}\n";
// wrapper.slang only imports `other`, so its entry for the shared inc.slang is ImportedModule —
// used to arbitrate the first-recorded-kind-wins rule across composite children.
const char* kWrapperSource = "import other;\n";

SlangResult saveSources(ISlangMutableFileSystem* fs)
{
    SLANG_RETURN_ON_FAIL(fs->saveFile("main.slang", kMainSource, strlen(kMainSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("inc.slang", kIncludeSource, strlen(kIncludeSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("inc2.slang", kInclude2Source, strlen(kInclude2Source)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("other.slang", kOtherSource, strlen(kOtherSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("extra.slang", kExtraSource, strlen(kExtraSource)));
    SLANG_RETURN_ON_FAIL(fs->saveFile("wrapper.slang", kWrapperSource, strlen(kWrapperSource)));
    return SLANG_OK;
}

SlangResult createSession(
    slang::IGlobalSession* globalSession,
    ISlangMutableFileSystem* fs,
    ComPtr<slang::ISession>& outSession)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::CompilerOptionEntry useUpToDateBinaryModule = {};
    useUpToDateBinaryModule.name = slang::CompilerOptionName::UseUpToDateBinaryModule;
    useUpToDateBinaryModule.value.kind = slang::CompilerOptionValueKind::Int;
    useUpToDateBinaryModule.value.intValue0 = 1;

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targets = &targetDesc;
    sessionDesc.targetCount = 1;
    sessionDesc.fileSystem = fs;
    sessionDesc.compilerOptionEntries = &useUpToDateBinaryModule;
    sessionDesc.compilerOptionEntryCount = 1;
    return globalSession->createSession(sessionDesc, outSession.writeRef());
}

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

/// Checks the fixture's four dependencies and their kinds; see the fixture comment for why
/// inc.slang must classify as IncludedFile even though an imported module also includes it.
void checkDependencyKinds(slang::IModule* module)
{
    SLANG_CHECK(module->getDependencyFileCount() == 4);

    SlangInt32 own = findDependency(module, "main.slang");
    SlangInt32 included = findDependency(module, "inc.slang");
    SlangInt32 included2 = findDependency(module, "inc2.slang");
    SlangInt32 imported = findDependency(module, "other.slang");
    SLANG_CHECK(own != -1);
    SLANG_CHECK(included != -1);
    SLANG_CHECK(included2 != -1);
    SLANG_CHECK(imported != -1);
    if (own == -1 || included == -1 || included2 == -1 || imported == -1)
        return;

    SLANG_CHECK(module->getDependencyKind(own) == slang::DependencyKind::OwnSource);
    SLANG_CHECK(module->getDependencyKind(included) == slang::DependencyKind::IncludedFile);
    SLANG_CHECK(module->getDependencyKind(included2) == slang::DependencyKind::IncludedFile);
    SLANG_CHECK(module->getDependencyKind(imported) == slang::DependencyKind::ImportedModule);
}

/// Returns the index of `suffix` in a component type's internal file dependency list, or -1.
Index findInternalDependency(ComponentType* component, const char* suffix)
{
    auto& files = component->getFileDependencies();
    for (Index i = 0; i < files.getCount(); i++)
    {
        if (UnownedStringSlice(files[i]->getPathInfo().getMostUniqueIdentity().getBuffer())
                .endsWith(suffix))
            return i;
    }
    return -1;
}

} // namespace

// Locates the 'fdkn' chunk header in a serialized module blob: the FourCC followed by the
// little-endian payload size (one kind byte per recorded dependency). This byte scan assumes
// the 8-byte pattern never appears inside another chunk's payload and that the dependency
// count fits in one byte — both hold for this fixture, and a violation aborts loudly below
// rather than corrupting the test.
static Index findFdknChunk(List<uint8_t>& bytes, SlangInt32 dependencyCount)
{
    char header[8] = {'f', 'd', 'k', 'n', char(dependencyCount), '\0', '\0', '\0'};
    Index foundAt = -1;
    for (Index i = 0; i + 8 <= bytes.getCount(); i++)
    {
        if (memcmp(bytes.getBuffer() + i, header, 8) == 0)
        {
            SLANG_CHECK_ABORT(foundAt == -1);
            foundAt = i;
        }
    }
    SLANG_CHECK_ABORT(foundAt != -1);
    return foundAt;
}

SLANG_UNIT_TEST(moduleDependencyKind, NoRenderApi)
{
    ComPtr<ISlangMutableFileSystem> fs(new MemoryFileSystem());
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(saveSources(fs)));

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;

    SlangInt32 dependencyCount = 0;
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
        // specialized component aggregate them.
        ComPtr<slang::IEntryPoint> entryPoint;
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));
        SLANG_CHECK(
            static_cast<EntryPoint*>(entryPoint.get())->getFileDependencyKind(0) ==
            slang::DependencyKind::OwnSource);

        slang::IComponentType* components[] = {module, entryPoint};
        ComPtr<slang::IComponentType> composite;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(session->createCompositeComponentType(
            components,
            SLANG_COUNT_OF(components),
            composite.writeRef(),
            diagnostics.writeRef())));
        auto compositeInternal = static_cast<ComponentType*>(composite.get());
        SLANG_CHECK(compositeInternal->getFileDependencies().getCount() == 4);
        for (Index i = 0; i < 4; i++)
        {
            SLANG_CHECK(
                compositeInternal->getFileDependencyKind(i) == module->getDependencyKind(i));
        }

        // only imports `other`, so it lists the shared inc.slang as ImportedModule; with
        // wrapper first, the composite reports inc.slang as ImportedModule.
        ComPtr<slang::IModule> wrapperModule(
            session->loadModule("wrapper", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(wrapperModule != nullptr);
        slang::IComponentType* wrapperFirstComponents[] = {wrapperModule, module};
        ComPtr<slang::IComponentType> wrapperFirstComposite;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(session->createCompositeComponentType(
            wrapperFirstComponents,
            SLANG_COUNT_OF(wrapperFirstComponents),
            wrapperFirstComposite.writeRef(),
            diagnostics.writeRef())));
        auto wrapperFirstInternal = static_cast<ComponentType*>(wrapperFirstComposite.get());
        Index sharedIndex = findInternalDependency(wrapperFirstInternal, "inc.slang");
        SLANG_CHECK(sharedIndex != -1);
        if (sharedIndex != -1)
        {
            SLANG_CHECK(
                wrapperFirstInternal->getFileDependencyKind(sharedIndex) ==
                slang::DependencyKind::ImportedModule);
        }

        // Renaming an entry point wraps it in a component that delegates kind queries.
        ComPtr<slang::IComponentType> renamed;
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(entryPoint->renameEntryPoint("renamedMain", renamed.writeRef())));
        SLANG_CHECK(
            static_cast<ComponentType*>(renamed.get())->getFileDependencyKind(0) ==
            slang::DependencyKind::OwnSource);

        // Specializing with a type from a module the fixture does not import folds that
        // module's files into the specialized component, tagged ImportedModule.
        ComPtr<slang::IModule> extraModule(session->loadModule("extra", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(extraModule != nullptr);
        auto extraType = extraModule->getLayout(0, diagnostics.writeRef())->findTypeByName("Extra");
        SLANG_CHECK_ABORT(extraType != nullptr);

        ComPtr<slang::IComponentType> specialized;
        slang::SpecializationArg specializationArgs[] = {
            slang::SpecializationArg::fromType(extraType)};
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(entryPoint->specialize(
            specializationArgs,
            SLANG_COUNT_OF(specializationArgs),
            specialized.writeRef(),
            diagnostics.writeRef())));
        auto specializedInternal = static_cast<ComponentType*>(specialized.get());
        SLANG_CHECK(specializedInternal->getFileDependencies().getCount() == 5);
        for (Index i = 0; i < 4; i++)
        {
            SLANG_CHECK(
                specializedInternal->getFileDependencyKind(i) == module->getDependencyKind(i));
        }
        SLANG_CHECK(
            specializedInternal->getFileDependencyKind(4) == slang::DependencyKind::ImportedModule);

        // Specializing with a type from the already-imported `other` module overlaps the
        // base's dependency list entirely: the dedup branch must skip the file and its kind
        // together, leaving count and per-index kinds unchanged.
        ComPtr<slang::IModule> otherModule(session->loadModule("other", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(otherModule != nullptr);
        auto otherType =
            otherModule->getLayout(0, diagnostics.writeRef())->findTypeByName("OtherVal");
        SLANG_CHECK_ABORT(otherType != nullptr);
        ComPtr<slang::IComponentType> overlapSpecialized;
        slang::SpecializationArg overlapArgs[] = {slang::SpecializationArg::fromType(otherType)};
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(entryPoint->specialize(
            overlapArgs,
            SLANG_COUNT_OF(overlapArgs),
            overlapSpecialized.writeRef(),
            diagnostics.writeRef())));
        auto overlapInternal = static_cast<ComponentType*>(overlapSpecialized.get());
        SLANG_CHECK(overlapInternal->getFileDependencies().getCount() == 4);
        for (Index i = 0; i < 4; i++)
        {
            SLANG_CHECK(overlapInternal->getFileDependencyKind(i) == module->getDependencyKind(i));
        }

        // A type-conformance component tags the files of the module that declares the
        // conformance as ImportedModule.
        auto layout = module->getLayout(0, diagnostics.writeRef());
        SLANG_CHECK_ABORT(layout != nullptr);
        ComPtr<slang::ITypeConformance> conformance;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(session->createTypeConformanceComponentType(
            layout->findTypeByName("MainVal"),
            layout->findTypeByName("IVal"),
            conformance.writeRef(),
            -1,
            diagnostics.writeRef())));
        // ITypeConformance and ComponentType each carry their own IComponentType subobject,
        // so reach the canonical one through queryInterface before casting to the internal type.
        ComPtr<slang::IComponentType> conformanceComponent;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(conformance->queryInterface(
            slang::IComponentType::getTypeGuid(),
            (void**)conformanceComponent.writeRef())));
        auto conformanceInternal = static_cast<ComponentType*>(conformanceComponent.get());
        SLANG_CHECK(conformanceInternal->getFileDependencies().getCount() == 4);
        for (Index i = 0; i < conformanceInternal->getFileDependencies().getCount(); i++)
        {
            SLANG_CHECK(
                conformanceInternal->getFileDependencyKind(i) ==
                slang::DependencyKind::ImportedModule);
        }

        dependencyCount = module->getDependencyFileCount();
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

        Index foundAt = findFdknChunk(bytes, dependencyCount);
        bytes[foundAt] = 'x';
        bytes[foundAt + 1] = 'x';

        ComPtr<ISlangMutableFileSystem> legacyFs(new MemoryFileSystem());
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(saveSources(legacyFs)));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            legacyFs->saveFile("main.slang-module", bytes.getBuffer(), bytes.getCount())));

        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(createSession(globalSession, legacyFs, session)));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);
        SLANG_CHECK_ABORT(UnownedStringSlice(module->getFilePath()).endsWith(".slang-module"));

        SLANG_CHECK(module->getDependencyFileCount() == dependencyCount);
        for (SlangInt32 i = 0; i < module->getDependencyFileCount(); i++)
        {
            SLANG_CHECK(module->getDependencyKind(i) == slang::DependencyKind::Unknown);
        }
    }

    // A kind byte outside this build's enumeration — a binary written by a newer compiler, or
    // a crafted one — must not leak out of the public API: the reader clamps it to Unknown
    // while the other entries keep their recorded kinds.
    {
        List<uint8_t> bytes;
        bytes.setCount(serialized->getBufferSize());
        memcpy(bytes.getBuffer(), serialized->getBufferPointer(), serialized->getBufferSize());

        Index foundAt = findFdknChunk(bytes, dependencyCount);
        // Overwrite the first payload byte (the module's own source, recorded first).
        bytes[foundAt + 8] = 0xFF;

        ComPtr<ISlangMutableFileSystem> clampFs(new MemoryFileSystem());
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(saveSources(clampFs)));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            clampFs->saveFile("main.slang-module", bytes.getBuffer(), bytes.getCount())));

        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(createSession(globalSession, clampFs, session)));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);
        SLANG_CHECK_ABORT(UnownedStringSlice(module->getFilePath()).endsWith(".slang-module"));

        SLANG_CHECK(module->getDependencyFileCount() == dependencyCount);
        SLANG_CHECK(
            module->getDependencyKind(findDependency(module, "main.slang")) ==
            slang::DependencyKind::Unknown);
        SLANG_CHECK(
            module->getDependencyKind(findDependency(module, "inc.slang")) ==
            slang::DependencyKind::IncludedFile);
        SLANG_CHECK(
            module->getDependencyKind(findDependency(module, "other.slang")) ==
            slang::DependencyKind::ImportedModule);
    }
}
