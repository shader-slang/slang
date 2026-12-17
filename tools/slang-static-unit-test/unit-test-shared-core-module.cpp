// unit-test-shared-core-module.cpp
//
// Inspect the modules directly to check which objects two global sessions
// share. The public factory can return a wrapper when API recording is enabled.
// Use the internal factory so we can cast the result to Session.

#include "core/slang-blob.h"
#include "slang/ir/slang-ir.h"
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

    // The core defines derivatives of dot in diff.meta.slang. Looking up the
    // associations of the generic function should load just that entry.
    auto coreDecl = firstCoreModule->getModuleDecl();
    SLANG_CHECK(coreDecl->mapDeclToCandidateExtensions.getCount() == 0);
    SLANG_CHECK(coreDecl->mapDeclToAssociatedDecls.getCount() == 0);
    auto dot = static_cast<Session*>(first.get())->getNameObj("dot");
    DeclAssociationList* derivatives = nullptr;
    for (auto decl : coreDecl->getDirectMemberDeclsOfName(dot))
    {
        if (auto generic = as<GenericDecl>(decl))
        {
            derivatives = coreDecl->findDeclAssociations(generic->inner);
            if (derivatives)
                break;
        }
    }
    SLANG_CHECK_ABORT(derivatives);
    SLANG_CHECK(derivatives->associations.getCount() > 0);
    SLANG_CHECK(coreDecl->mapDeclToAssociatedDecls.getCount() == 1);
    SLANG_CHECK(secondCoreModule->getModuleDecl()->mapDeclToAssociatedDecls.getCount() == 0);

    // Precompilation needs a private copy before it can decorate instructions.
    auto sharedIR = secondCoreModule->getIRModule();
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(firstCoreModule->ensurePrivateIRModule()));
    SLANG_CHECK(firstCoreModule->getIRModule() != sharedIR);
    SLANG_CHECK(firstCoreModule->getIRModule()->getName() == firstCoreModule->getNameObj());
    SLANG_CHECK(secondCoreModule->getIRModule() == sharedIR);

    // If a file changes on disk, the second import must keep the new bytes.
    // A later import with the original contents can still reuse the first blob.
    auto original = RawBlob::create("abc", 3);
    auto different = RawBlob::create("xyz", 3);
    auto same = RawBlob::create("abc", 3);
    auto fileBeforeLookup = different;
    SLANG_CHECK_ABORT(original.get() != same.get());
    static_cast<Session*>(first.get())->shareStandardModuleFile("example", original);
    static_cast<Session*>(second.get())->shareStandardModuleFile("example", different);
    static_cast<Session*>(second.get())->shareStandardModuleFile("example", same);
    SLANG_CHECK(different.get() == fileBeforeLookup.get());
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

SLANG_UNIT_TEST(privateGLSLModuleIR, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    desc.enableGLSL = true;
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> globals[2];
    IRModule* glslIR[2] = {};
    for (Index i = 0; i < 2; ++i)
    {
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            slang_createGlobalSessionImpl(&desc, &internalDesc, globals[i].writeRef())));
        auto session = static_cast<Session*>(globals[i].get());
        auto glsl = session->getBuiltinModule(slang::BuiltinModuleName::GLSL);
        SLANG_CHECK_ABORT(glsl);
        glslIR[i] = glsl->getIRModule();
        SLANG_CHECK_ABORT(glslIR[i]);

        // The linker identifies the GLSL module by comparing these name pointers.
        SLANG_CHECK(glslIR[i]->getName() == session->glslModuleName);
    }
    SLANG_CHECK(glslIR[0] != glslIR[1]);
}

SLANG_UNIT_TEST(sharedStandardModuleIdentity, NoRenderApi)
{
    if (!slang_getEmbeddedCoreModule())
    {
        SLANG_IGNORE_TEST;
    }

    // A standalone test executable can be deployed without standard modules.
    // If the file is present, both imports must succeed.
    const char* moduleName = "slang/numerics";
    if (!findStandardModulePath(moduleName).getLength())
    {
        SLANG_IGNORE_TEST;
    }

    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> globals[2];
    ComPtr<slang::ISession> sessions[2];
    // Importing slang.numerics requires experimental features.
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
    SLANG_CHECK_ABORT(modules[0]->getIRModule() == modules[1]->getIRModule());

    auto sharedIR = modules[1]->getIRModule();
    // Precompilation must leave the other session's IR alone. The new copy
    // keeps the declared name, even when the import path includes a directory.
    auto session = static_cast<Session*>(globals[0].get());
    SLANG_CHECK_ABORT(sharedIR->getName());
    auto localName = session->getNameObj(sharedIR->getName()->text);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(modules[0]->precompileForTarget(SLANG_SPIRV, nullptr)));
    SLANG_CHECK(modules[1]->getIRModule() == sharedIR);
    SLANG_CHECK(modules[0]->getIRModule() != sharedIR);
    SLANG_CHECK(modules[0]->getIRModule()->getName() == localName);
}

SLANG_UNIT_TEST(privateUserModuleIR, NoRenderApi)
{
    // An application can pass the very same blob to two sessions. Its lifetime
    // and contents are under the application's control. Sharing IR by blob
    // identity could reuse stale instructions if the client changes the bytes.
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
