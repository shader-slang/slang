// unit-test-shared-core-module.cpp
//
// Inspect the modules directly to check which objects two global sessions
// share. Use the internal factory so recording proxies cannot hide the objects.

#include "core/slang-blob.h"
#include "slang/slang-global-session.h"
#include "slang/slang-internal.h"
#include "slang/slang-module.h"
#include "slang/slang-session.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(sharedCoreModuleIdentity, NoRenderApi)
{
    if (!slang_getEmbeddedCoreModule())
    {
        SLANG_IGNORE_TEST;
    }

    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> first;
    ComPtr<slang::IGlobalSession> second;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, first.writeRef())));
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, second.writeRef())));

    auto core = slang::BuiltinModuleName::Core;
    auto firstCoreModule = static_cast<Session*>(first.get())->getBuiltinModule(core);
    auto secondCoreModule = static_cast<Session*>(second.get())->getBuiltinModule(core);
    SLANG_CHECK_ABORT(firstCoreModule && secondCoreModule);
    SLANG_CHECK(firstCoreModule->getModuleDecl() != secondCoreModule->getModuleDecl());
    SLANG_CHECK_ABORT(firstCoreModule->getIRModule());
    SLANG_CHECK(firstCoreModule->getIRModule() == secondCoreModule->getIRModule());

    // A fresh session has no reason to read all the extension declarations.
    SLANG_CHECK(firstCoreModule->getModuleDecl()->mapDeclToCandidateExtensions.getCount() == 0);
    SLANG_CHECK(firstCoreModule->getModuleDecl()->mapDeclToAssociatedDecls.getCount() == 0);

    // Precompilation needs a private copy before it can decorate instructions.
    auto sharedIR = secondCoreModule->getIRModule();
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(firstCoreModule->ensurePrivateIRModule()));
    SLANG_CHECK(firstCoreModule->getIRModule() != sharedIR);
    SLANG_CHECK(secondCoreModule->getIRModule() == sharedIR);

    // The contents of a standard module file can change between imports.
    auto original = RawBlob::create("abc", 3);
    auto different = RawBlob::create("xyz", 3);
    auto same = RawBlob::create("abc", 3);
    auto changedFile = different;
    SLANG_CHECK_ABORT(original.get() != same.get());
    static_cast<Session*>(first.get())->shareStandardModuleFile("example", original);
    static_cast<Session*>(second.get())->shareStandardModuleFile("example", different);
    static_cast<Session*>(second.get())->shareStandardModuleFile("example", same);
    SLANG_CHECK(different.get() == changedFile.get());
    SLANG_CHECK(original.get() == same.get());

    // The bootstrap compiler must load its own copy of the module it is building.
    internalDesc.isBootstrap = true;
    ComPtr<slang::IGlobalSession> bootstrapSession;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        slang_createGlobalSessionImpl(&desc, &internalDesc, bootstrapSession.writeRef())));
    auto bootstrapCoreModule =
        static_cast<Session*>(bootstrapSession.get())->getBuiltinModule(core);
    SLANG_CHECK_ABORT(bootstrapCoreModule);
    SLANG_CHECK(bootstrapCoreModule->getIRModule() != sharedIR);
}

SLANG_UNIT_TEST(sharedStandardModuleIdentity, NoRenderApi)
{
    if (!slang_getEmbeddedCoreModule())
    {
        SLANG_IGNORE_TEST;
    }

    // Static builds may not have a standard module directory beside the
    // executable. Once the file is present, both imports must succeed.
    const char* moduleName = "slang/numerics";
    if (!findStandardModulePath(moduleName).getLength())
    {
        SLANG_IGNORE_TEST;
    }

    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> globals[2];
    ComPtr<slang::ISession> sessions[2];
    slang::CompilerOptionEntry option = {};
    option.name = slang::CompilerOptionName::ExperimentalFeature;
    option.value.intValue0 = 1;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.compilerOptionEntries = &option;
    sessionDesc.compilerOptionEntryCount = 1;

    Module* modules[2] = {};
    for (Index i = 0; i < 2; ++i)
    {
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            slang_createGlobalSessionImpl(&desc, &internalDesc, globals[i].writeRef())));
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(globals[i]->createSession(sessionDesc, sessions[i].writeRef())));
        modules[i] = static_cast<Module*>(sessions[i]->loadModule(moduleName));
        SLANG_CHECK_ABORT(modules[i]);
    }

    SLANG_CHECK(modules[0]->getModuleDecl() != modules[1]->getModuleDecl());
    SLANG_CHECK_ABORT(modules[0]->getIRModule());
    SLANG_CHECK(modules[0]->getIRModule() == modules[1]->getIRModule());
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(modules[0]->ensurePrivateIRModule()));
    SLANG_CHECK(modules[0]->getIRModule() != modules[1]->getIRModule());
}

SLANG_UNIT_TEST(privateUserModuleIR, NoRenderApi)
{
    // An application can pass the very same blob to two sessions. Its lifetime
    // and contents are under the application's control, so the compiler should
    // never publish it in the shared module cache.
    ComPtr<slang::IGlobalSession> globals[2];
    ComPtr<slang::ISession> sessions[2];
    SlangGlobalSessionDesc globalDesc = {};
    GlobalSessionInternalDesc internalDesc = {};
    slang::SessionDesc desc = {};
    for (Index i = 0; i < 2; ++i)
    {
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            slang_createGlobalSessionImpl(&globalDesc, &internalDesc, globals[i].writeRef())));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(globals[i]->createSession(desc, sessions[i].writeRef())));
    }

    ComPtr<slang::ISession> producer;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(globals[0]->createSession(desc, producer.writeRef())));
    auto source = producer->loadModuleFromSourceString(
        "example",
        "example.slang",
        "public int getValue() { return 42; }");
    SLANG_CHECK_ABORT(source);
    ComPtr<slang::IBlob> file;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(source->serialize(file.writeRef())));

    Module* modules[2];
    for (Index i = 0; i < 2; ++i)
    {
        modules[i] = static_cast<Module*>(
            sessions[i]->loadModuleFromIRBlob("example", "example.slang-module", file));
        SLANG_CHECK_ABORT(modules[i]);
        SLANG_CHECK_ABORT(modules[i]->getIRModule());
    }
    SLANG_CHECK(modules[0]->getIRModule() != modules[1]->getIRModule());
}
