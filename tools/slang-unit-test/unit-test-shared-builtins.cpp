// unit-test-shared-builtins.cpp
//
// Exercise the public API with overlapping global sessions. Each session must
// keep its own settings and remain usable when another session goes away.

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <thread>

using namespace Slang;

SLANG_UNIT_TEST(sharedBuiltinModuleOwnership, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    desc.enableGLSL = true;
    ComPtr<slang::IGlobalSession> first;
    ComPtr<slang::IGlobalSession> second;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang_createGlobalSession2(&desc, first.writeRef())));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang_createGlobalSession2(&desc, second.writeRef())));

    // A builtin module exposes its linkage through getSession(). Following that link
    // must never give a caller access to another global session's mutable state.
    slang::SessionDesc sessionDesc = {};
    for (auto global : {first.get(), second.get()})
    {
        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(global->createSession(sessionDesc, session.writeRef())));
        for (auto name : {"core", "glsl"})
        {
            auto module = session->loadModule(name);
            SLANG_CHECK_ABORT(module);
            SLANG_CHECK(module->getSession()->getGlobalSession() == global);
        }
    }
}

SLANG_UNIT_TEST(sharedBuiltinLateLoad, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    desc.enableGLSL = true;
    ComPtr<slang::IGlobalSession> donor;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang_createGlobalSession2(&desc, donor.writeRef())));

    // A session created without GLSL can still load it later. This extends just
    // that session's builtin scopes, even while another core-only session exists.
    ComPtr<slang::IBlob> archive;
    auto glsl = slang::BuiltinModuleName::GLSL;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        donor->saveBuiltinModule(glsl, SLANG_ARCHIVE_TYPE_RIFF, archive.writeRef())));
    ComPtr<slang::IGlobalSession> receiver;
    ComPtr<slang::IGlobalSession> other;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(receiver.writeRef())));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(other.writeRef())));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        receiver->loadBuiltinModule(glsl, archive->getBufferPointer(), archive->getBufferSize())));
    slang::SessionDesc sessionDesc = {};
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(receiver->createSession(sessionDesc, session.writeRef())));
    auto module = session->loadModule("glsl");
    SLANG_CHECK_ABORT(module);
    SLANG_CHECK(module->getSession()->getGlobalSession() == receiver.get());

    ComPtr<slang::IBlob> unexpected;
    SLANG_CHECK(SLANG_FAILED(
        other->saveBuiltinModule(glsl, SLANG_ARCHIVE_TYPE_RIFF, unexpected.writeRef())));
}

/// Compile a fresh module so every call performs lookup against the global session's builtins.
static bool _tryCompileWithBuiltins(slang::IGlobalSession* global, const char* source)
{
    slang::SessionDesc desc = {};
    ComPtr<slang::ISession> session;
    if (SLANG_FAILED(global->createSession(desc, session.writeRef())))
        return false;

    return session->loadModuleFromSourceString("m", "m.slang", source) != nullptr;
}

/// Force linking against the core IR as well as lookup against the local AST.
static bool _tryLinkWithCoreModule(slang::IGlobalSession* global)
{
    slang::TargetDesc target = {};
    target.format = SLANG_SPIRV;
    slang::SessionDesc desc = {};
    desc.targets = &target;
    desc.targetCount = 1;
    ComPtr<slang::ISession> session;
    if (SLANG_FAILED(global->createSession(desc, session.writeRef())))
        return false;

    const char* source = R"(
        RWStructuredBuffer<float> output;
        [shader("compute")]
        [numthreads(1, 1, 1)]
        void main(uint3 id : SV_DispatchThreadID)
        {
            float3 v = float3(id);
            output[id.x] = dot(v, v);
        }
    )";
    auto module = session->loadModuleFromSourceString("m", "m.slang", source);
    if (!module)
        return false;

    ComPtr<slang::IEntryPoint> entryPoint;
    if (SLANG_FAILED(module->findEntryPointByName("main", entryPoint.writeRef())))
        return false;

    ComPtr<slang::IComponentType> linked;
    if (SLANG_FAILED(entryPoint->link(linked.writeRef())))
        return false;

    ComPtr<slang::IBlob> code;
    return SLANG_SUCCEEDED(linked->getEntryPointCode(0, 0, code.writeRef()));
}

/// Exercise both initial loading and linking on the thread that owns this session.
static bool _tryCreateSessionAndLinkWithCoreModule(ComPtr<slang::IGlobalSession>& global)
{
    if (SLANG_FAILED(slang::createGlobalSession(global.writeRef())))
        return false;
    return _tryLinkWithCoreModule(global);
}

SLANG_UNIT_TEST(sharedBuiltinLifetime, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> first;
    ComPtr<slang::IGlobalSession> second;

    // Session creation can overlap as well as the first request for linking
    // information. Keep both sessions alive until the worker has finished.
    bool compiled = false;
    std::thread worker([&]() { compiled = _tryCreateSessionAndLinkWithCoreModule(first); });
    bool compiledOnMainThread = _tryCreateSessionAndLinkWithCoreModule(second);
    worker.join();
    SLANG_CHECK(compiled);
    SLANG_CHECK_ABORT(compiledOnMainThread);

    // Releasing one session must leave the other free to keep using the core.
    first.setNull();
    SLANG_CHECK(_tryLinkWithCoreModule(second));
}

SLANG_UNIT_TEST(sharedBuiltinExtension, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> first;
    ComPtr<slang::IGlobalSession> second;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(first.writeRef())));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(second.writeRef())));

    SLANG_ALLOW_DEPRECATED_BEGIN
    first->addBuiltins("extension", "public int extensionValue() { return 42; }");
    SLANG_ALLOW_DEPRECATED_END

    const char* source = "int f() { return extensionValue(); }";
    SLANG_CHECK(_tryCompileWithBuiltins(first, source));
    SLANG_CHECK(!_tryCompileWithBuiltins(second, source));
}

SLANG_UNIT_TEST(sharedBuiltinSaveAfterLookup, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(global.writeRef())));

    // Looking up one extension leaves most of the core's lookup tables unread.
    // Saving the core must preserve the entry we used and the ones we skipped.
    const char* source = "float f() { return float.dzero(); }";
    SLANG_CHECK_ABORT(_tryCompileWithBuiltins(global, source));

    // Both writers traverse the same core instructions. Storing temporary
    // data on those instructions during serialization would cause a data race.
    ComPtr<slang::IGlobalSession> other;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(other.writeRef())));
    ComPtr<slang::IBlob> archive;
    ComPtr<slang::IBlob> otherArchive;
    SlangResult otherResult = SLANG_FAIL;
    std::thread worker(
        [&]()
        { otherResult = other->saveCoreModule(SLANG_ARCHIVE_TYPE_RIFF, otherArchive.writeRef()); });
    auto result = global->saveCoreModule(SLANG_ARCHIVE_TYPE_RIFF, archive.writeRef());
    worker.join();
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(otherResult));
    SLANG_CHECK_ABORT(otherArchive && otherArchive->getBufferSize());

    ComPtr<slang::IGlobalSession> restored;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        slang_createGlobalSessionWithoutCoreModule(SLANG_API_VERSION, restored.writeRef())));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        restored->loadCoreModule(archive->getBufferPointer(), archive->getBufferSize())));
    SLANG_CHECK(_tryCompileWithBuiltins(restored, source));
    SLANG_CHECK(_tryLinkWithCoreModule(restored));
}

SLANG_UNIT_TEST(sharedBuiltinParentLifetime, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(global.writeRef())));

    slang::SessionDesc desc = {};
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(global->createSession(desc, session.writeRef())));

    // The compilation session now holds the last reference to its parent.
    // It needs the parent's AST state both during lookup and during teardown.
    global.setNull();
    SLANG_CHECK(
        session->loadModuleFromSourceString("m", "m.slang", "float f() { return float.dzero(); }"));
    session.setNull();
}
