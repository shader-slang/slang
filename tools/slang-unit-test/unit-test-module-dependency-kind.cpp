// unit-test-module-dependency-kind.cpp
//
// Tests for IModule::getDependencyKind: each entry in a module's file dependency list is
// classified as the module's own source file, a file pulled in by `#include`, or a file folded
// in from an imported module, and the classification survives serialization into a
// `.slang-module` and loading the module back from that binary.

#include "core/slang-memory-file-system.h"
#include "slang-com-ptr.h"
#include "slang.h"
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

} // namespace

SLANG_UNIT_TEST(moduleDependencyKind, NoRenderApi)
{
    const char* mainSource = "#include \"inc.slang\"\n"
                             "import other;\n"
                             "public int mainValue() { return incValue() + otherValue(); }\n";
    const char* includeSource = "public int incValue() { return 1; }\n";
    const char* otherSource = "public int otherValue() { return 2; }\n";

    ComPtr<ISlangMutableFileSystem> fs(new MemoryFileSystem());
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(fs->saveFile("main.slang", mainSource, strlen(mainSource))));
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(fs->saveFile("inc.slang", includeSource, strlen(includeSource))));
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(fs->saveFile("other.slang", otherSource, strlen(otherSource))));

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;

    slang::CompilerOptionEntry useUpToDateBinaryModule = {};
    useUpToDateBinaryModule.name = slang::CompilerOptionName::UseUpToDateBinaryModule;
    useUpToDateBinaryModule.value.kind = slang::CompilerOptionValueKind::Int;
    useUpToDateBinaryModule.value.intValue0 = 1;

    slang::SessionDesc sessionDesc = {};
    sessionDesc.fileSystem = fs;
    sessionDesc.compilerOptionEntries = &useUpToDateBinaryModule;
    sessionDesc.compilerOptionEntryCount = 1;

    ComPtr<slang::IBlob> serialized;
    {
        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(globalSession->createSession(sessionDesc, session.writeRef())));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);

        checkDependencyKinds(module);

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
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(globalSession->createSession(sessionDesc, session.writeRef())));
        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModule("main", diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);
        SLANG_CHECK_ABORT(UnownedStringSlice(module->getFilePath()).endsWith(".slang-module"));

        checkDependencyKinds(module);
    }
}
