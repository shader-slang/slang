// unit-test-builtin-ir.cpp
#include "core/slang-blob.h"
#include "core/slang-riff.h"
#include "core/slang-stream.h"
#include "slang-deprecated.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/serialization/slang-serialize-ir.h"
#include "slang/serialization/slang-serialize-types.h"
#include "slang/serialization/slang-serialize.h"
#include "slang/slang-global-session.h"
#include "slang/slang-internal.h"
#include "slang/slang-module.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

#include <atomic>
#include <thread>

using namespace Slang;

namespace
{
RefPtr<IRModule> makeLibrary(Session* session)
{
    auto module = IRModule::create(session);
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());
    auto type = builder.getFloatType();
    auto funcType = builder.getFuncType(0, nullptr, type);
    auto makeFunc = [&](const char* name)
    {
        auto func = builder.createFunc();
        func->setFullType(funcType);
        builder.addExportDecoration(func, UnownedStringSlice(name));
        return func;
    };

    auto func = makeFunc("probe");
    makeFunc("probe");
    auto helper = makeFunc("helper");
    auto derivative = makeFunc("derivative");
    makeFunc("unused");
    builder.addAnnotation(func, AnnotationKind::ForwardDerivative, derivative);

    // Include a forward branch, a typed parameter and two distinct payloads.
    builder.setInsertInto(func);
    auto entry = builder.emitBlock();
    auto target = builder.emitBlock();
    builder.setInsertInto(target);
    auto param = builder.emitParam(type);
    builder.emitReturn(builder.emitAdd(type, param, builder.getFloatValue(type, 1.5)));
    builder.setInsertInto(entry);
    builder.emitCallInst(type, helper, 0, nullptr);
    IRInst* arg = builder.getFloatValue(type, -3.25);
    builder.emitBranch(target, 1, &arg);
    return module;
}

SlangResult writeLibrary(IRModule* module, OwnedMemoryStream& stream)
{
    {
        RIFF::Builder builder;
        RIFF::BuildCursor cursor(builder);
        SLANG_SCOPED_RIFF_BUILDER_LIST_CHUNK(cursor, PropertyKeys<IRModule>::IRModule);
        writeSerializedModuleIR(cursor, module, nullptr);
        SLANG_RETURN_ON_FAIL(builder.writeTo(&stream));
    }
    return SLANG_OK;
}

SlangResult readLibrary(Session* session, RefPtr<BuiltinIR>& archive, RefPtr<IRModule>& eager)
{
    OwnedMemoryStream stream(FileAccess::ReadWrite);
    SLANG_RETURN_ON_FAIL(writeLibrary(makeLibrary(session), stream));
    auto data = stream.getContents();
    auto root = RIFF::RootChunk::getFromBlob(data.getBuffer(), data.getCount());
    if (!root)
        return SLANG_FAIL;
    auto chunk = root->getFirstChild().get();
    SLANG_RETURN_ON_FAIL(readSerializedModuleIR(chunk, session, nullptr, eager));
    return readSerializedBuiltinIR(chunk, session, nullptr, nullptr, archive);
}

Index countFunctions(IRModule* module)
{
    Index count = 0;
    for (auto global : module->getGlobalInsts())
        if (as<IRFunc>(global))
            ++count;
    return count;
}
} // namespace

SLANG_UNIT_TEST(builtinIRMultipleLibraries, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, global.writeRef())));
    auto session = static_cast<Session*>(global.get());

    // Only the second library supplies "probe". Its call to "helper" must
    // also select the definition in the first library on a later pass.
    RefPtr<BuiltinIR> first;
    {
        auto module = IRModule::create(session);
        IRBuilder builder(module);
        builder.setInsertInto(module->getModuleInst());
        builder.addExportDecoration(builder.createFunc(), UnownedStringSlice("helper"));
        builder.addExportDecoration(builder.createFunc(), UnownedStringSlice("unrelated"));
        OwnedMemoryStream stream(FileAccess::ReadWrite);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(writeLibrary(module, stream)));
        auto data = stream.getContents();
        auto root = RIFF::RootChunk::getFromBlob(data.getBuffer(), data.getCount());
        SLANG_CHECK_ABORT(root);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(readSerializedBuiltinIR(
            root->getFirstChild().get(),
            session,
            nullptr,
            nullptr,
            first)));
    }
    RefPtr<BuiltinIR> second;
    RefPtr<IRModule> eager;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(readLibrary(session, second, eager)));
    auto input = IRModule::create(session);
    IRBuilder builder(input);
    builder.setInsertInto(input->getModuleInst());
    builder.addImportDecoration(builder.createFunc(), UnownedStringSlice("probe"));

    IRInst* helper = nullptr;
    for (bool annotations : {false, true})
    {
        List<IRModule*> modules;
        modules.add(input);
        BuiltinIRLink link;
        link.add(first, 0);
        link.add(second, 1);
        link.add(first, 1);
        link.load(modules, annotations);
        SLANG_CHECK_ABORT(modules.getCount() == 3 && modules[1] == input);
        SLANG_CHECK(countFunctions(modules[0]) == 1);
        SLANG_CHECK(countFunctions(modules[2]) == (annotations ? 4 : 3));
        auto matches = modules[0]->findSymbolByMangledName("helper");
        SLANG_CHECK_ABORT(matches.getCount() == 1);
        if (helper)
            SLANG_CHECK(matches[0] == helper);
        helper = matches[0];
        link.release();
    }
    SLANG_CHECK(!first->isFullyLoaded() && !second->isFullyLoaded());
    SLANG_CHECK(countFunctions(first->getFullModule()) == 2);
    SLANG_CHECK(countFunctions(second->getFullModule()) == 5);
}

SLANG_UNIT_TEST(builtinIRSelection, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, global.writeRef())));
    auto session = static_cast<Session*>(global.get());
    RefPtr<BuiltinIR> archive;
    RefPtr<IRModule> eager;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(readLibrary(session, archive, eager)));
    SLANG_CHECK(countFunctions(eager) == 5);

    // Start with just a prelink dependency. The archive owns all the data
    // needed for later requests even after the input stream has gone away.
    List<IRInst*> helpers;
    {
        auto read = archive->findSymbols(UnownedStringSlice("helper"), helpers);
        SLANG_CHECK_ABORT(helpers.getCount() == 1 && !helpers[0]->hasUses());
        auto partial = helpers[0]->getModule();
        SLANG_CHECK(countFunctions(partial) == 1);
        auto matches = partial->findSymbolByMangledName("helper");
        SLANG_CHECK(matches.getCount() == 1 && matches[0] == helpers[0]);
    }

    auto input = IRModule::create(session);
    IRBuilder builder(input);
    builder.setInsertInto(input->getModuleInst());
    builder.addImportDecoration(builder.createFunc(), UnownedStringSlice("probe"));
    IRModule* inputs[] = {input};
    IRModule* linked = nullptr;
    IRFunc* func = nullptr;
    {
        auto read = archive->loadForLink(ArrayView<IRModule*>(inputs, 1), false, linked);
        SLANG_CHECK_ABORT(linked == helpers[0]->getModule());
        SLANG_CHECK(countFunctions(linked) == 3);
        SLANG_CHECK(helpers[0]->hasUses());
        SLANG_CHECK(linked->findSymbolByMangledName("helper")[0] == helpers[0]);
        auto matches = linked->findSymbolByMangledName("probe");
        SLANG_CHECK_ABORT(matches.getCount() == 2);
        func = as<IRFunc>(matches[0]);
        SLANG_CHECK_ABORT(func);
        SLANG_CHECK(linked->findSymbolByMangledName("derivative").getCount() == 0);
        auto info = linked->_getOrCreateLinkingInfo();
        SLANG_CHECK(info->getAnnotationsForTarget(func).getCount() == 0);
    }
    {
        // An autodiff link through the same import needs the reverse annotation
        // and its operand, but must keep the original function and its uses.
        IRModule* annotated = nullptr;
        auto read = archive->loadForLink(ArrayView<IRModule*>(inputs, 1), true, annotated);
        SLANG_CHECK_ABORT(annotated == linked);
        SLANG_CHECK(countFunctions(annotated) == 4);
        SLANG_CHECK(annotated->findSymbolByMangledName("probe")[0] == func);
        auto info = annotated->_getOrCreateLinkingInfo();
        SLANG_CHECK(info->getAnnotationsForTarget(func).getCount() == 1);
    }
    {
        List<IRInst*> matches;
        auto read = archive->findSymbols(UnownedStringSlice("probe"), matches);
        SLANG_CHECK_ABORT(matches.getCount() == 2 && matches[0] == func);
    }

    // Completing a partially read library must preserve identities, serialized
    // order, forward references, and the original ordinary IR interfaces.
    SLANG_CHECK(!archive->isFullyLoaded());
    auto full = archive->getFullModule();
    SLANG_CHECK(archive->isFullyLoaded());
    SLANG_CHECK(full == linked && full == archive->getFullModule());
    SLANG_CHECK(full->findSymbolByMangledName("probe")[0] == func);
    SLANG_CHECK(countFunctions(full) == countFunctions(eager));
    OwnedMemoryStream expected(FileAccess::ReadWrite);
    OwnedMemoryStream actual(FileAccess::ReadWrite);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(writeLibrary(eager, expected)));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(writeLibrary(full, actual)));
    SLANG_CHECK_ABORT(expected.getContents().getCount() == actual.getContents().getCount());
    SLANG_CHECK(
        memcmp(
            expected.getContents().getBuffer(),
            actual.getContents().getBuffer(),
            actual.getContents().getCount()) == 0);

    // Rewrite a use and detach the function *before* walking its blocks.
    // Deferring a body behind the ordinary IR API would hide this use.
    IRFloatLit* arg = nullptr;
    IRFloatLit* replacement = nullptr;
    for (auto inst : func->getModule()->getGlobalInsts())
    {
        if (auto literal = as<IRFloatLit>(inst))
        {
            if (literal->value.floatVal == -3.25)
                arg = literal;
            if (literal->value.floatVal == 1.5)
                replacement = literal;
        }
    }
    SLANG_CHECK_ABORT(arg && arg->hasUses() && replacement);
    arg->replaceUsesWith(replacement);
    func->removeFromParent();
    auto block = func->getFirstBlock();
    SLANG_CHECK_ABORT(block);
    auto branch = block->getTerminator();
    SLANG_CHECK(branch->getOperand(0) == func->getLastBlock());
    SLANG_CHECK(!arg->hasUses() && branch->getOperand(1) == replacement);
}

SLANG_UNIT_TEST(builtinIRBackingBlob, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto session = env.getSessionImpl();
    RefPtr<BuiltinIR> archive;
    {
        OwnedMemoryStream stream(FileAccess::ReadWrite);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(writeLibrary(makeLibrary(session), stream)));
        auto bytes = stream.getContents();
        auto file = RawBlob::create(bytes.getBuffer(), bytes.getCount());
        SLANG_CHECK_ABORT(file);
        auto root = RIFF::RootChunk::getFromBlob(file);
        SLANG_CHECK_ABORT(root);
        auto chunk = root->getFirstChild().get();

        // An unrelated blob cannot keep views into this chunk alive.
        auto other = RawBlob::create(bytes.getBuffer(), bytes.getCount());
        SLANG_CHECK_ABORT(SLANG_FAILED(
            readSerializedBuiltinIR(chunk, session, nullptr, nullptr, archive, other)));
        SLANG_CHECK_ABORT(!archive);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            readSerializedBuiltinIR(chunk, session, nullptr, nullptr, archive, file)));
    }

    // Only the archive still owns the file when the bodies are first needed.
    List<IRInst*> matches;
    {
        auto read = archive->findSymbols(UnownedStringSlice("probe"), matches);
        SLANG_CHECK_ABORT(matches.getCount() == 2);
        SLANG_CHECK(countFunctions(matches[0]->getModule()) == 4);
    }
    SLANG_CHECK(!archive->isFullyLoaded());
    SLANG_CHECK(countFunctions(archive->getFullModule()) == 5);
}

SLANG_UNIT_TEST(builtinIRInputInvalidation, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, global.writeRef())));
    auto session = static_cast<Session*>(global.get());
    RefPtr<BuiltinIR> archive;
    RefPtr<IRModule> eager;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(readLibrary(session, archive, eager)));

    auto input = IRModule::create(session);
    IRBuilder builder(input);
    builder.setInsertInto(input->getModuleInst());
    IRModule* inputs[] = {input};
    IRModule* linked = nullptr;
    auto link = [&]()
    { return archive->loadForLink(ArrayView<IRModule*>(inputs, 1), false, linked); };
    {
        auto read = link();
        SLANG_CHECK(countFunctions(linked) == 0);
    }

    // A cached empty result must not hide a new import on the same input.
    input->_invalidateLinkingInfo();
    builder.addImportDecoration(builder.createFunc(), UnownedStringSlice("helper"));
    {
        auto read = link();
        SLANG_CHECK(linked->findSymbolByMangledName("helper").getCount() == 1);
        SLANG_CHECK(countFunctions(linked) == 1);
    }
    input->_invalidateLinkingInfo();
    builder.addImportDecoration(builder.createFunc(), UnownedStringSlice("unused"));
    {
        auto read = link();
        SLANG_CHECK(linked->findSymbolByMangledName("unused").getCount() == 1);
        SLANG_CHECK(countFunctions(linked) == 2);
    }
    SLANG_CHECK(!archive->isFullyLoaded());
}

SLANG_UNIT_TEST(builtinIRConcurrentLoads, NoRenderApi)
{
    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, global.writeRef())));
    auto session = static_cast<Session*>(global.get());
    RefPtr<BuiltinIR> archive;
    RefPtr<IRModule> eager;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(readLibrary(session, archive, eager)));

    auto input = IRModule::create(session);
    IRBuilder builder(input);
    builder.setInsertInto(input->getModuleInst());
    builder.addImportDecoration(builder.createFunc(), UnownedStringSlice("probe"));
    IRModule* inputs[] = {input};
    IRInst* symbols[4] = {};
    std::atomic<int> ready = 0;
    auto run = [&](int i)
    {
        ++ready;
        while (ready.load() < 4)
            std::this_thread::yield();
        if (i == 0)
        {
            List<IRInst*> matches;
            auto read = archive->findSymbols(UnownedStringSlice("probe"), matches);
            if (matches.getCount() == 2)
                symbols[i] = matches[0];
        }
        else
        {
            IRModule* linked = nullptr;
            auto read = archive->loadForLink(ArrayView<IRModule*>(inputs, 1), i == 1, linked);
            auto matches = linked->findSymbolByMangledName("probe");
            if (matches.getCount() == 2)
                symbols[i] = matches[0];
            linked->_ensureLinkingInfo();
        }
    };
    std::thread a(run, 0), b(run, 1), c(run, 2);
    run(3);
    a.join();
    b.join();
    c.join();
    SLANG_CHECK_ABORT(symbols[0]);
    for (auto symbol : symbols)
        SLANG_CHECK(symbol == symbols[0]);
    SLANG_CHECK(!archive->isFullyLoaded());
    auto full = archive->getFullModule();
    SLANG_CHECK(full->findSymbolByMangledName("probe")[0] == symbols[0]);
    SLANG_CHECK(countFunctions(full) == countFunctions(eager));
}

SLANG_UNIT_TEST(builtinIRCoreLink, NoRenderApi)
{
    if (!slang_getEmbeddedCoreModule())
    {
        SLANG_IGNORE_TEST;
    }

    SlangGlobalSessionDesc desc = {};
    GlobalSessionInternalDesc internalDesc = {};
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSessionImpl(&desc, &internalDesc, global.writeRef())));
    auto session = static_cast<Session*>(global.get());
    auto core = session->getBuiltinModule(slang::BuiltinModuleName::Core);
    SLANG_CHECK_ABORT(core && core->getDeferredBuiltinIR());

    // Exercise lowering, prelink and final linking before and after a client
    // explicitly requests the full core module. Both paths must agree.
    auto compile = [&]() -> ComPtr<ISlangBlob>
    {
        ComPtr<SlangCompileRequest> request;
        if (SLANG_FAILED(global->createCompileRequest(request.writeRef())))
            return nullptr;
        request->setCodeGenTarget(SLANG_HLSL);
        auto unit = request->addTranslationUnit(SLANG_SOURCE_LANGUAGE_SLANG, "probe");
        request->addTranslationUnitSourceString(unit, "probe.slang", R"(
            RWStructuredBuffer<float> data;
            [Differentiable] float f(float x) { return sin(x) * x; }
            [numthreads(1,1,1)]
            void main() { data[0] = fwd_diff(f)(diffPair(data[0], 1.0f)).d; }
        )");
        request->addEntryPoint(unit, "main", SLANG_STAGE_COMPUTE);
        ComPtr<ISlangBlob> code;
        if (SLANG_FAILED(request->compile()) ||
            SLANG_FAILED(request->getEntryPointCodeBlob(0, 0, code.writeRef())))
            return nullptr;
        return code;
    };
    auto selected = compile();
    SLANG_CHECK_ABORT(selected && selected->getBufferSize());
    auto warm = compile();
    SLANG_CHECK_ABORT(warm && warm->getBufferSize() == selected->getBufferSize());
    SLANG_CHECK(
        memcmp(selected->getBufferPointer(), warm->getBufferPointer(), selected->getBufferSize()) ==
        0);
    SLANG_CHECK(core->getDeferredBuiltinIR());
    auto full = core->getIRModule();
    SLANG_CHECK_ABORT(full && full->getModuleInst());
    SLANG_CHECK(!core->getDeferredBuiltinIR());
    auto complete = compile();
    SLANG_CHECK_ABORT(complete && complete->getBufferSize() == selected->getBufferSize());
    SLANG_CHECK(
        memcmp(
            selected->getBufferPointer(),
            complete->getBufferPointer(),
            selected->getBufferSize()) == 0);
}
