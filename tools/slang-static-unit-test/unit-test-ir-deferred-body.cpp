// unit-test-ir-deferred-body.cpp

#include "core/slang-blob.h"
#include "core/slang-platform.h"
#include "core/slang-riff.h"
#include "core/slang-stream.h"
#include "slang-com-ptr.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/serialization/slang-serialize-ir.h"
#include "slang/serialization/slang-serialize-types.h"
#include "slang/serialization/slang-serialize.h"
#include "slang/slang-compiler-api.h"
#include "unit-test/slang-unit-test.h"

#include <atomic>
#include <cstring>
#include <thread>

using namespace Slang;

namespace
{

/// What blob `_roundTripWithBlobMode` hands the reader. Only `Matching` permits deferral;
/// the other two must fall back to an eager load and produce an identical module.
enum class BlobMode
{
    /// The blob the bytes were parsed out of.
    Matching,
    /// No blob, which is what a caller reading from its own buffer supplies.
    Null,
    /// An identical copy at a different address -- the shape `addLibraryReference` had.
    Mismatched,
};

Index _countChildrenOf(IRInst* inst)
{
    Index count = 0;
    for (IRInst* child : inst->getChildren())
    {
        SLANG_UNUSED(child);
        count++;
    }
    return count;
}

/// Round-trips a module whose decoration has children of its own. A deferred load that
/// dropped the decoration's subtree shows up as `outActualChildren < outExpectedChildren`.
/// `outBodyWasDeferred` distinguishes a real exercise of the rule from an eager load.
void _roundTripDecorationWithChildren(
    slang::IGlobalSession* globalSession,
    Index& outExpectedChildren,
    Index& outActualChildren,
    bool& outBodyWasDeferred)
{
    outExpectedChildren = 0;
    outActualChildren = 0;
    outBodyWasDeferred = false;

    Session* session = static_cast<Session*>(globalSession);

    // Build a function whose decoration is itself a parent, and which also has a body.
    //
    // The shape is the point, not what the instructions mean. A global value's children
    // are its decorations followed by its body, and deferral cuts between the two -- so a
    // decoration with children of its own puts instructions on the eager side of that cut
    // at the same depth as instructions on the deferred side.
    // `DifferentiableTypeDictionaryDecoration` is used only because it is a decoration
    // declared `parent = true`; nothing here depends on autodiff.
    RefPtr<IRModule> original = IRModule::create(session);
    IRInst* originalFunc = nullptr;
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        originalFunc = builder.createFunc();

        IRInst* dict = builder.addDifferentiableTypeDictionaryDecoration(originalFunc);
        IRInst* floatType = builder.getFloatType();
        builder.addDifferentiableTypeEntry(dict, floatType, floatType);
        builder.addDifferentiableTypeEntry(dict, floatType, floatType);

        // Something to defer. With only decorations, nothing is deferred and the round
        // trip would say nothing about the cut.
        builder.setInsertInto(originalFunc);
        builder.emitBlock();
        builder.emitReturn();
    }

    if (IRInst* dict =
            originalFunc->findDecorationImpl(kIROp_DifferentiableTypeDictionaryDecoration))
    {
        outExpectedChildren = _countChildrenOf(dict);
    }

    OwnedMemoryStream stream(FileAccess::ReadWrite);
    {
        RIFF::Builder riffBuilder;
        RIFF::BuildCursor cursor(riffBuilder);
        // The IR chunk is written as the root, so it can be found again without pulling in
        // the surrounding module-container layout, which this has no use for.
        SLANG_SCOPED_RIFF_BUILDER_LIST_CHUNK(cursor, PropertyKeys<IRModule>::IRModule);
        writeSerializedModuleIR(cursor, original, nullptr);
        if (SLANG_FAILED(riffBuilder.writeTo(&stream)))
            return;
    }

    // Read back out of a blob, which is what makes deferral possible: the flat table holds
    // spans into these bytes rather than copies, so a body decoded later needs them still
    // alive. `readSerializedModuleIR` loads eagerly when handed null.
    const auto contents = stream.getContents();
    List<uint8_t> bytes;
    bytes.addRange(contents.getBuffer(), contents.getCount());
    ComPtr<ISlangBlob> blob = ListBlob::create(bytes);

    auto rootChunk = RIFF::RootChunk::getFromBlob(blob->getBufferPointer(), blob->getBufferSize());
    if (!rootChunk)
        return;

    // The root here is the `ir  ` list chunk written above, and the module is its first
    // child -- the same step `ModuleChunk::findIR()` takes. Handing the list chunk itself
    // to the reader instead walks the wrong level and corrupts the heap.
    auto irChunk = rootChunk->getFirstChild().get();
    if (!irChunk)
        return;

    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(readSerializedModuleIR(irChunk, session, nullptr, blob, reloaded)))
        return;

    IRInst* func = nullptr;
    for (IRInst* child : reloaded->getModuleInst()->getChildren())
    {
        if (child->getOp() == kIROp_Func)
        {
            func = child;
            break;
        }
    }
    if (!func)
        return;

    outBodyWasDeferred = func->m_hasDeferredBody;

    // Walking the decoration list does not materialize the body -- that is the access
    // pattern decorations are kept eager to serve, and the one this rule protects.
    if (IRInst* dict = func->findDecorationImpl(kIROp_DifferentiableTypeDictionaryDecoration))
    {
        outActualChildren = _countChildrenOf(dict);
    }
}


/// Writes a complete module, materializing any deferred bodies through the writer.
SlangResult _serializeModule(IRModule* module, ComPtr<ISlangBlob>& outBlob)
{
    OwnedMemoryStream stream(FileAccess::ReadWrite);
    {
        RIFF::Builder riffBuilder;
        RIFF::BuildCursor cursor(riffBuilder);
        SLANG_SCOPED_RIFF_BUILDER_LIST_CHUNK(cursor, PropertyKeys<IRModule>::IRModule);
        writeSerializedModuleIR(cursor, module, nullptr);
        SLANG_RETURN_ON_FAIL(riffBuilder.writeTo(&stream));
    }

    const auto contents = stream.getContents();
    List<uint8_t> bytes;
    bytes.addRange(contents.getBuffer(), contents.getCount());
    outBlob = ListBlob::create(bytes);
    return SLANG_OK;
}

/// Serializes `module` and reads it back with the requested byte-retention mode.
SlangResult _roundTripModule(
    IRModule* module,
    Session* session,
    ComPtr<ISlangBlob>& outBlob,
    RefPtr<IRModule>& outModule,
    BlobMode blobMode = BlobMode::Matching)
{
    SLANG_RETURN_ON_FAIL(_serializeModule(module, outBlob));
    auto rootChunk =
        RIFF::RootChunk::getFromBlob(outBlob->getBufferPointer(), outBlob->getBufferSize());
    if (!rootChunk)
        return SLANG_FAIL;
    // The root is the `ir  ` list chunk written above and the module is its first child --
    // the step `ModuleChunk::findIR()` takes. Handing the list chunk itself to the reader
    // walks the wrong level and corrupts the heap.
    auto irChunk = rootChunk->getFirstChild().get();
    if (!irChunk)
        return SLANG_FAIL;

    ISlangBlob* blobForReader = outBlob;
    ComPtr<ISlangBlob> decoyBlob;
    switch (blobMode)
    {
    case BlobMode::Null:
        blobForReader = nullptr;
        break;
    case BlobMode::Mismatched:
        // Same bytes, different allocation. Deferral must decline: the chunk pointers and
        // spans refer into `outBlob`, so retaining this one would keep the wrong memory
        // alive and leave the views dangling the moment `outBlob` went away.
        decoyBlob = RawBlob::create(outBlob->getBufferPointer(), outBlob->getBufferSize());
        blobForReader = decoyBlob;
        break;
    case BlobMode::Matching:
        break;
    }

    return readSerializedModuleIR(irChunk, session, nullptr, blobForReader, outModule);
}

/// Builds a typed two-block function whose entry branches forward with a literal argument.
/// The second block adds another literal and returns it. A name hint supplies string data
/// as well, so serializing this fixture checks edges, types, ordering and scalar payloads.
RefPtr<IRModule> _createForwardReferenceModule(Session* session)
{
    RefPtr<IRModule> module = IRModule::create(session);
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());
    auto floatType = builder.getFloatType();
    auto func = builder.createFunc();
    func->setFullType(builder.getFuncType(0, nullptr, floatType));
    builder.addNameHintDecoration(func, UnownedStringSlice("forwardReferenceProbe"));
    builder.setInsertInto(func);
    auto entry = builder.emitBlock();
    auto target = builder.emitBlock();
    builder.setInsertInto(target);
    auto param = builder.emitParam(floatType);
    auto sum = builder.emitAdd(floatType, param, builder.getFloatValue(floatType, 1.5));
    builder.emitReturn(sum);
    builder.setInsertInto(entry);
    IRInst* arg = builder.getFloatValue(floatType, -3.25);
    builder.emitBranch(target, 1, &arg);
    return module;
}

/// Finds the fixture function without traversing its body or triggering materialization.
IRFunc* _findFixtureFunction(IRModule* module)
{
    for (auto global : module->getGlobalInsts())
        if (auto func = as<IRFunc>(global))
            return func;
    return nullptr;
}

/// Compares the deterministic encoding, including type/operand indices and literal/string
/// payloads. Module-local pointers are encoded as indices, so fresh allocations compare.
bool _serializedContentsMatch(ISlangBlob* expected, ISlangBlob* actual)
{
    return expected->getBufferSize() == actual->getBufferSize() &&
           ::memcmp(
               expected->getBufferPointer(),
               actual->getBufferPointer(),
               expected->getBufferSize()) == 0;
}

/// Checks the nested body contents used by the publication test, not just its block.
/// Each add must still name the shared float type and the literal values written below.
bool _matchesConcurrentBody(IRInst* func, Index addCount)
{
    IRInst* block = func->getFirstChild();
    if (!block || block->getOp() != kIROp_Block || block->getNextInst())
        return false;
    IRInst* inst = block->getFirstChild();
    for (Index i = 0; i < addCount; ++i)
    {
        if (!inst || inst->getOp() != kIROp_Add || inst->getOperandCount() != 2)
            return false;
        auto type = inst->getFullType();
        auto left = as<IRFloatLit>(inst->getOperand(0));
        auto right = as<IRFloatLit>(inst->getOperand(1));
        if (!type || type->getOp() != kIROp_FloatType || !left || !right ||
            left->getFullType() != type || right->getFullType() != type ||
            left->value.floatVal != IRFloatingPointValue(i) || right->value.floatVal != 1.0)
            return false;
        inst = inst->getNextInst();
    }
    return inst && inst->getOp() == kIROp_Return && !inst->getNextInst();
}

/// Races many threads to first-touch the same deferred bodies. `outMismatches` counts
/// threads that saw an incomplete body or incorrect operands, types or literal values.
/// `outDeferredCount` distinguishes an exercise of materialization from an eager
/// load, which races nothing.
///
/// Scoped to materialization deliberately: running whole compiles concurrently on a shared
/// global session is documented as unsupported and crashes either way, so a test shaped
/// that way would exercise unsupported usage rather than this mechanism.
void _materializeBodiesConcurrently(
    slang::IGlobalSession* globalSession,
    Index& outDeferredCount,
    Index& outMismatches)
{
    outDeferredCount = 0;
    outMismatches = 0;

    Session* session = static_cast<Session*>(globalSession);

    // Enough functions that the threads spread across bodies rather than all queuing on
    // one, and enough instructions per body that a partially published chain is visible as
    // a short one rather than needing exact timing to catch.
    static const Index kFuncCount = 64;
    static const Index kBodyInstCount = 24;

    RefPtr<IRModule> original = IRModule::create(session);
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        for (Index f = 0; f < kFuncCount; ++f)
        {
            IRInst* func = builder.createFunc();
            // Decorations are required for this to test what it claims. A deferred body is
            // published into the link *after the last decoration*, so with none the body
            // attaches at `first`, the decoration walk starts at null and ends immediately,
            // and the acquire on that link is never exercised.
            builder.addNameHintDecoration(func, UnownedStringSlice("concurrentProbe"));
            builder.setInsertInto(func);
            builder.emitBlock();
            for (Index i = 0; i < kBodyInstCount - 2; ++i)
            {
                IRType* floatType = builder.getFloatType();
                builder.emitAdd(
                    floatType,
                    builder.getFloatValue(floatType, IRFloatingPointValue(i)),
                    builder.getFloatValue(floatType, IRFloatingPointValue(1)));
            }
            builder.emitReturn();
            builder.setInsertInto(original->getModuleInst());
        }
    }

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(_roundTripModule(original, session, blob, reloaded)))
        return;

    List<IRInst*> funcs;
    for (IRInst* child : reloaded->getModuleInst()->getChildren())
    {
        if (child->getOp() == kIROp_Func)
            funcs.add(child);
    }
    if (funcs.getCount() != kFuncCount)
        return;

    for (IRInst* func : funcs)
    {
        if (func->m_hasDeferredBody)
            outDeferredCount++;
    }

    // Verify the fixture independently before asking the same content checker to inspect
    // concurrent readers. A setup failure must not look like zero publication failures.
    for (IRInst* child : original->getModuleInst()->getChildren())
    {
        if (child->getOp() == kIROp_Func && !_matchesConcurrentBody(child, kBodyInstCount - 2))
        {
            outMismatches++;
            return;
        }
    }

    // Released together so every thread arrives at the same untouched body at once. Staggered
    // starts would let each body finish materializing before the next thread reached it,
    // which is the uncontended case the other tests already cover.
    static const int kThreadCount = 8;
    std::atomic<bool> go{false};
    std::atomic<Index> mismatches{0};
    List<std::thread> threads;
    for (int t = 0; t < kThreadCount; ++t)
    {
        threads.add(std::thread(
            [&, threadIndex = t]()
            {
                while (!go.load(std::memory_order_acquire))
                    std::this_thread::yield();
                // Half the threads publish, half walk decorations. Materializing from
                // every thread exercises the mutex but not the barrier that matters most:
                // the decoration walk is the one reader allowed to observe the publication
                // link *without* going through `ensureBodyMaterialized`, which is why
                // `getFirstDecoration`, `getNextDecoration` and
                // `IRDecorationList::Iterator::operator++` load it with acquire. Unless
                // some thread is walking decorations while another publishes into
                // `lastDecoration->next`, the competing access is not exercised. This
                // checks observed contents under contention; an ordinary x86 run cannot
                // establish that acquire/release ordering is correct. Run this test under
                // ThreadSanitizer where supported to check the synchronization as well.
                const bool walksDecorations = (threadIndex % 2) == 1;
                for (Index i = 0; i < funcs.getCount(); ++i)
                {
                    if (walksDecorations)
                    {
                        // Must never run past the decorations into a body that another
                        // thread is publishing. Counting is enough to catch it: a walk
                        // that continues into the body returns more than there are
                        // decorations.
                        Index decorationCount = 0;
                        for (IRDecoration* decoration : funcs[i]->getDecorations())
                        {
                            SLANG_UNUSED(decoration);
                            decorationCount++;
                        }
                        // Exactly the one decoration added above. More than that means the
                        // walk followed a link into a body another thread was publishing
                        // and kept going, counting body instructions as decorations.
                        if (decorationCount != 1)
                            mismatches.fetch_add(1);
                    }
                    else
                    {
                        // The first touch of each body: this is what takes the loader's
                        // mutex and, on the winning thread, publishes the chain with a
                        // release store.
                        funcs[i]->ensureBodyMaterialized();
                        if (!_matchesConcurrentBody(funcs[i], kBodyInstCount - 2))
                            mismatches.fetch_add(1);
                    }
                }
            }));
    }
    go.store(true, std::memory_order_release);
    for (auto& thread : threads)
        thread.join();

    outMismatches = mismatches.load();
}


/// Round-trips a module with a chosen blob mode, reporting whether deferral was taken
/// (`outDeferredLoaderInstalled`) and what was loaded (`outInstCount`, which must match
/// across modes).
void _roundTripWithBlobMode(
    slang::IGlobalSession* globalSession,
    BlobMode blobMode,
    bool& outDeferredLoaderInstalled,
    Index& outInstCount)
{
    outDeferredLoaderInstalled = false;
    outInstCount = 0;

    Session* session = static_cast<Session*>(globalSession);

    // A module with several bodies, so a deferred load has something to defer and an
    // eager one has something to get wrong.
    RefPtr<IRModule> original = IRModule::create(session);
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        for (Index f = 0; f < 8; ++f)
        {
            IRInst* func = builder.createFunc();
            builder.setInsertInto(func);
            builder.emitBlock();
            IRType* floatType = builder.getFloatType();
            for (Index i = 0; i < 6; ++i)
            {
                builder.emitAdd(
                    floatType,
                    builder.getFloatValue(floatType, IRFloatingPointValue(i)),
                    builder.getFloatValue(floatType, IRFloatingPointValue(1)));
            }
            builder.emitReturn();
            builder.setInsertInto(original->getModuleInst());
        }
    }

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(_roundTripModule(original, session, blob, reloaded, blobMode)))
        return;

    outDeferredLoaderInstalled = (reloaded->getDeferredBodyLoader() != nullptr);

    // Counting every instruction forces every body to materialize if it was deferred, and
    // reads every body if it was not -- so the same number must come back either way. That
    // is the property the fallbacks exist to preserve: declining deferral may cost time,
    // but it must never change what was loaded.
    Index count = 0;
    for (IRInst* global : reloaded->getModuleInst()->getChildren())
    {
        count++;
        for (IRInst* child : global->getChildren())
        {
            count++;
            for (IRInst* grandchild : child->getChildren())
            {
                SLANG_UNUSED(grandchild);
                count++;
            }
        }
    }
    outInstCount = count;
}

/// Counts the instructions inside a global's blocks -- the part of it a deferred load
/// leaves encoded, and so the part a mishandled splice loses.
Index _countBodyInstsOf(IRInst* global)
{
    Index count = 0;
    for (IRInst* block : global->getChildren())
        count += _countChildrenOf(block);
    return count;
}

/// Which mutation entry point `_mutateGlobalWithDeferredBody` drives.
enum class DeferredParentMutation
{
    /// Splice a block in right after the last decoration -- the exact link a deferred body
    /// is published into, and so the one a stale read lands on.
    InsertAfterLastDecoration,
    /// Append a block to a global whose existing body is still encoded. Where it lands
    /// says whether `getLastDecorationOrChild` decoded the body before answering.
    InsertAtEnd,
    /// Unlink the last decoration of a global whose body is still encoded.
    RemoveLastDecoration,
};

/// What a mutation left behind, measured on the reloaded global after it ran.
struct DeferredParentMutationResult
{
    /// Body instructions counted on the module before it was serialized, and on the
    /// reloaded global after the mutation. They agree only if the body survived.
    Index expectedBodyInsts = 0;
    Index actualBodyInsts = 0;
    /// The global's children after the mutation, and where the spliced block landed among
    /// them (-1 when the mutation spliced nothing).
    Index childCount = 0;
    Index splicedChildIndex = -1;
    Index decorationCount = 0;
    /// Whether the body really was still encoded when the mutation ran. Without this an
    /// eager load would satisfy every check above while testing nothing.
    bool bodyWasDeferred = false;
};

/// Runs `mutation` against a global whose body is still encoded, and reports what it left.
///
/// Both the surviving body and the spliced block's final position matter. The body says
/// the mutation did not destroy what it could not see; the position says the mutation saw
/// the whole list rather than the decorations alone, which is the difference between
/// appending after the body and appending in front of it.
DeferredParentMutationResult _mutateGlobalWithDeferredBody(
    slang::IGlobalSession* globalSession,
    DeferredParentMutation mutation)
{
    DeferredParentMutationResult result;

    Session* session = static_cast<Session*>(globalSession);

    RefPtr<IRModule> original = IRModule::create(session);
    IRInst* originalFunc = nullptr;
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        originalFunc = builder.createFunc();
        // A decoration is required for this to test what it claims. A deferred body is
        // published into the link *after the last decoration*, so a global with none has
        // no stale link for a splice to land on.
        builder.addNameHintDecoration(originalFunc, UnownedStringSlice("mutationProbe"));
        builder.setInsertInto(originalFunc);
        builder.emitBlock();
        IRType* floatType = builder.getFloatType();
        for (Index i = 0; i < 10; ++i)
        {
            builder.emitAdd(
                floatType,
                builder.getFloatValue(floatType, IRFloatingPointValue(i)),
                builder.getFloatValue(floatType, IRFloatingPointValue(1)));
        }
        builder.emitReturn();
    }
    result.expectedBodyInsts = _countBodyInstsOf(originalFunc);

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(_roundTripModule(original, session, blob, reloaded)))
        return result;

    IRInst* func = nullptr;
    for (IRInst* global : reloaded->getModuleInst()->getChildren())
    {
        if (global->getOp() == kIROp_Func)
        {
            func = global;
            break;
        }
    }
    if (!func)
        return result;

    // Read before anything below can decode it: past this point the test only means
    // something if this was true.
    result.bodyWasDeferred = func->m_hasDeferredBody;

    // The block to splice has to be built somewhere other than `func`. Every way of adding
    // one to `func` directly goes through an accessor that decodes it first, which is
    // precisely the state this test needs it to still be in.
    IRBuilder builder(reloaded);
    builder.setInsertInto(reloaded->getModuleInst());
    IRInst* scratch = builder.createFunc();
    builder.setInsertInto(scratch);
    IRInst* splicedBlock = builder.emitBlock();
    bool splicedIntoFunc = true;

    // `getLastDecoration` walks with `peekNextInst` and so does not decode anything, which
    // is what leaves each mutation below reaching a parent whose body is still encoded.
    switch (mutation)
    {
    case DeferredParentMutation::InsertAfterLastDecoration:
        splicedBlock->insertAfter(func->getLastDecoration());
        break;
    case DeferredParentMutation::InsertAtEnd:
        splicedBlock->insertAtEnd(func);
        break;
    case DeferredParentMutation::RemoveLastDecoration:
        func->getLastDecoration()->removeFromParent();
        splicedIntoFunc = false;
        break;
    }

    for (IRInst* child : func->getChildren())
    {
        if (splicedIntoFunc && child == splicedBlock)
            result.splicedChildIndex = result.childCount;
        result.childCount++;
        // The spliced block is empty, so this counts the original body alone.
        result.actualBodyInsts += _countChildrenOf(child);
    }
    for (IRDecoration* decoration : func->getDecorations())
    {
        SLANG_UNUSED(decoration);
        result.decorationCount++;
    }

    return result;
}


/// What a round trip left of a global whose children are [decoration, body, decoration].
struct TrailingDecorationResult
{
    Index expectedChildCount = 0;
    Index actualChildCount = 0;
    Index expectedBodyInsts = 0;
    Index actualBodyInsts = 0;
    /// Decorations the decoration walk yields. The walk stops at the first non-decoration,
    /// so this is 1 even though the global carries two.
    Index walkedDecorations = 0;
    /// Whether the last entry in the combined decoration/child list came back as the
    /// trailing name-hint decoration.
    bool trailingDecorationIsLastChild = false;
    bool bodyWasDeferred = false;
};

/// Round-trips a global that carries a decoration *after* its body.
///
/// `IRBuilder::addDecoration` always inserts at the head, so the serializer never emits
/// this shape on its own; it is built here by moving the second decoration to the end.
TrailingDecorationResult _roundTripTrailingDecoration(slang::IGlobalSession* globalSession)
{
    TrailingDecorationResult result;
    Session* session = static_cast<Session*>(globalSession);

    RefPtr<IRModule> original = IRModule::create(session);
    IRInst* originalFunc = nullptr;
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        originalFunc = builder.createFunc();

        // Leading decoration, then a body.
        builder.addNameHintDecoration(originalFunc, UnownedStringSlice("leading"));
        builder.setInsertInto(originalFunc);
        builder.emitBlock();
        IRType* floatType = builder.getFloatType();
        for (Index i = 0; i < 6; ++i)
        {
            builder.emitAdd(
                floatType,
                builder.getFloatValue(floatType, IRFloatingPointValue(i)),
                builder.getFloatValue(floatType, IRFloatingPointValue(1)));
        }
        builder.emitReturn();

        // Then a decoration placed after it, which is the shape under test.
        IRDecoration* trailing = builder.addDecoration(
            originalFunc,
            kIROp_NameHintDecoration,
            builder.getStringValue(UnownedStringSlice("trailing")));
        trailing->insertAtEnd(originalFunc);
    }

    // `getDecorationsAndChildren()`, not `getChildren()`: the latter starts after the
    // last *leading* decoration, so it would not see the leading one at all.
    for (IRInst* child : originalFunc->getDecorationsAndChildren())
    {
        result.expectedChildCount++;
        result.expectedBodyInsts += _countChildrenOf(child);
    }

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(_roundTripModule(original, session, blob, reloaded)))
        return result;

    IRInst* func = nullptr;
    for (IRInst* global : reloaded->getModuleInst()->getChildren())
    {
        if (global->getOp() == kIROp_Func)
        {
            func = global;
            break;
        }
    }
    if (!func)
        return result;

    // Read before anything below decodes it.
    result.bodyWasDeferred = func->m_hasDeferredBody;

    // The decoration walk must stop at the block, so it sees only the leading decoration.
    for (IRDecoration* decoration : func->getDecorations())
    {
        SLANG_UNUSED(decoration);
        result.walkedDecorations++;
    }

    // Materializes, and checks the whole list came back once and in order.
    IRInst* lastChild = nullptr;
    for (IRInst* child : func->getDecorationsAndChildren())
    {
        result.actualChildCount++;
        result.actualBodyInsts += _countChildrenOf(child);
        lastChild = child;
    }
    result.trailingDecorationIsLastChild =
        lastChild != nullptr && lastChild->getOp() == kIROp_NameHintDecoration;

    return result;
}


/// What a round trip made of a module that does, or does not, contain a reference from an
/// eager instruction into another global's body.
struct CrossRegionResult
{
    bool loaderInstalled = false;
    /// Instructions counted on the module before serializing and on the one read back.
    /// The two shapes differ between the control and the crossing case, so each round
    /// trip is only ever compared against its own original.
    Index expectedInstCount = 0;
    Index actualInstCount = 0;
};

/// Counts every global, its decorations and children, and their children.
Index _countModuleInsts(IRModule* module)
{
    Index count = 0;
    for (IRInst* global : module->getModuleInst()->getDecorationsAndChildren())
    {
        count++;
        for (IRInst* child : global->getDecorationsAndChildren())
        {
            count++;
            count += _countChildrenOf(child);
        }
    }
    return count;
}

/// Round-trips two functions. When `withCrossRegionReference`, a decoration on the second
/// -- eager, since decorations lead a global's child list -- takes an instruction from
/// *inside the first function's body* as its operand.
///
/// That is the shape deferral cannot support: the eager decoration is wired at load time,
/// but its operand sits in a region the load walk deliberately left unallocated, so it
/// would resolve to a null slot. `IRBuilder` never produces this shape, which is why the
/// module is built by hand.
CrossRegionResult _roundTripCrossRegion(
    slang::IGlobalSession* globalSession,
    bool withCrossRegionReference)
{
    CrossRegionResult result;
    Session* session = static_cast<Session*>(globalSession);

    RefPtr<IRModule> original = IRModule::create(session);
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());

        IRInst* first = builder.createFunc();
        builder.addNameHintDecoration(first, UnownedStringSlice("first"));
        builder.setInsertInto(first);
        builder.emitBlock();
        IRType* floatType = builder.getFloatType();
        IRInst* insideFirstsBody = nullptr;
        for (Index i = 0; i < 6; ++i)
        {
            insideFirstsBody = builder.emitAdd(
                floatType,
                builder.getFloatValue(floatType, IRFloatingPointValue(i)),
                builder.getFloatValue(floatType, IRFloatingPointValue(1)));
        }
        builder.emitReturn();

        builder.setInsertInto(original->getModuleInst());
        IRInst* second = builder.createFunc();
        if (withCrossRegionReference)
        {
            // The operand is deliberately ill-typed for a name hint; only the operand
            // *edge* matters, and the serializer records it as a plain index.
            builder.addDecoration(second, kIROp_NameHintDecoration, insideFirstsBody);
        }
        else
        {
            builder.addNameHintDecoration(second, UnownedStringSlice("second"));
        }
        builder.setInsertInto(second);
        builder.emitBlock();
        builder.emitReturn();
    }

    result.expectedInstCount = _countModuleInsts(original);

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    if (SLANG_FAILED(_roundTripModule(original, session, blob, reloaded)))
        return result;

    result.loaderInstalled = (reloaded->getDeferredBodyLoader() != nullptr);
    // Counting forces every body to materialize if any was deferred, and reads every body
    // if none was -- so the same total must come back either way.
    result.actualInstCount = _countModuleInsts(reloaded);
    return result;
}

} // namespace


// Checks that a decoration's own children survive on-demand loading.
//
// This guards the `inEagerDecoration` rule in `_computeDeferralRegions`. Decorations are kept
// eager because the symbol index reads them without materializing anything, and a
// decoration that is itself a parent means keeping the decoration is not enough: its
// children are reachable only through it, so nothing on that path would ever trigger the
// materialization that would supply them. Keeping only the decoration inst gives back a
// decoration that silently has no children.
//
// The module under test is built directly rather than compiled from source, and the
// building happens inside slang because that is where the IR builders live. The shape does
// not occur in any module the compiler produces -- a scan over every serialized decoration
// in the builtin modules finds zero with children, and a precompiled module built from
// autodiff source has none either -- so a test driven by a shader would pass whether this
// rule were implemented or not. The IR permits the shape (decorations can be declared
// `parent = true`), which is what makes the rule worth having and worth testing, and
// building the module directly is the only way to test it that cannot go vacuous.
SLANG_UNIT_TEST(irDeferredBodyKeepsDecorationChildren, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    Index expectedChildren = 0;
    Index actualChildren = 0;
    bool bodyWasDeferred = false;
    _roundTripDecorationWithChildren(
        globalSession,
        expectedChildren,
        actualChildren,
        bodyWasDeferred);

    // Guards the premise: if the decoration ever stops being built with children, the
    // comparison below would hold trivially and this test would check nothing.
    SLANG_CHECK_ABORT(expectedChildren == 2);

    // Guards the premise: an eager load keeps everything, so it would say nothing here.
    SLANG_CHECK(bodyWasDeferred);

    // The assertion the rule is about. Under the bug this replaces, the decoration comes
    // back with no children at all: they sit at the same depth as body instructions and
    // were skipped along with them, and materializing the body later does not supply them,
    // because the body's encoding starts after the decorations.
    SLANG_CHECK(actualChildren == expectedChildren);
}

// Checks that concurrent first-touch materialization of a deferred body is safe.
//
// Several threads can reach the same deferred body at once, because the modules holding
// those bodies are shared. That is what the loader's mutex and the acquire/release
// publication of a body exist for: a body is built as a detached chain and attached with
// a single release store, and every list traversal loads those links with acquire, so a
// walker sees either no body or a complete one.
//
// The other tests here are single-threaded, which leaves that protocol unexercised.
//
// Deliberately scoped to materialization rather than to whole compiles. Compiling
// concurrently against one shared global session is documented as unsupported --
// `include/slang.h` states a global session is not thread-safe and that front-end work
// requires external synchronization -- and measurably crashes, with on-demand loading
// either on or off. A test shaped that way would be exercising unsupported usage rather
// than this mechanism, and would fail no matter what this PR did.
//
// The concurrency Slang does support is the serial-frontend/parallel-backend workflow in
// docs/user-guide/08-compiling.md, which `irDeferredBodyMaterializesOnTheSupportedConcurrentPath`
// covers; this test drives the same protocol directly. Both are clean at 16 threads in
// either mode.
SLANG_UNIT_TEST(irDeferredBodyConcurrentMaterialization, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    Index deferredCount = 0;
    Index mismatches = 0;
    _materializeBodiesConcurrently(globalSession, deferredCount, mismatches);

    // An eager load races nothing, so it would make the assertion below meaningless.
    SLANG_CHECK(deferredCount > 0);

    // Every thread must have seen a complete body every time. A body published before its
    // instructions were fully linked shows up here as a short child list.
    SLANG_CHECK(mismatches == 0);
}

// Runs the documented serial-frontend/parallel-backend workflow and checks every thread
// gets the same answer.
//
// The counterpart to the test above: that one drives `ensureBodyMaterialized` directly on a
// synthetic module, proving the protocol works but not that anything real exercises it.
// This one follows docs/user-guide/08-compiling.md -- load, specialize and `link()` on one
// thread, then `getEntryPointCode()` from many. `link()` leaves bodies it did not need
// encoded, so emit is what walks them, and these threads reach them concurrently.
SLANG_UNIT_TEST(irDeferredBodyMaterializesOnTheSupportedConcurrentPath, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    // ---- serial front end: everything up to and including link() ----
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    static const char* kSource = R"(
interface IScale { float apply(float v); }
struct Doubler : IScale { float apply(float v) { return v * 2.0f; } }
float scaleAll<T : IScale>(T s, float v) { return s.apply(v); }
RWStructuredBuffer<float> gOut;
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float4x4 m = float4x4(1.0f);
    float3 v = normalize(float3(1.0f, 2.0f, 3.0f));
    Doubler d;
    gOut[tid.x] = scaleAll(d, dot(v, mul(m, float4(v, 1.0f)).xyz)) + sqrt(abs(v.y));
}
)";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "supportedConcurrentPath",
        "supportedConcurrentPath.slang",
        kSource,
        diagnostics.writeRef()));
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    SLANG_CHECK_ABORT(
        module->findEntryPointByName("computeMain", entryPoint.writeRef()) == SLANG_OK);
    slang::IComponentType* components[] = {module, entryPoint};
    ComPtr<slang::IComponentType> composed;
    SLANG_CHECK_ABORT(
        session->createCompositeComponentType(components, 2, composed.writeRef()) == SLANG_OK);
    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(composed->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    // Snapshot only global flags: walking their children here would consume the very
    // work this test must leave for the backend. Some frontend materialization is fine;
    // at least one of these particular bodies must be first touched by codegen below.
    List<IRInst*> deferredBeforeCodegen;
    for (auto& coreModule : asInternal(globalSession.get())->coreModules)
    {
        for (auto global : coreModule->getIRModule()->getGlobalInsts())
        {
            if (global->m_hasDeferredBody.load(std::memory_order_acquire))
                deferredBeforeCodegen.add(global);
        }
    }
    SLANG_CHECK_ABORT(deferredBeforeCodegen.getCount() > 0);

    // ---- parallel back end: the one concurrent use the API documents as supported ----
    const int kThreadCount = 8;
    List<String> outputs;
    outputs.setCount(kThreadCount);
    List<uint8_t> succeeded;
    succeeded.setCount(kThreadCount);
    ::memset(succeeded.getBuffer(), 0, size_t(kThreadCount));

    std::atomic<bool> go{false};
    List<std::thread> threads;
    for (int i = 0; i < kThreadCount; i++)
    {
        threads.add(std::thread(
            [&, i]()
            {
                while (!go.load(std::memory_order_acquire))
                    std::this_thread::yield();
                ComPtr<slang::IBlob> code;
                ComPtr<slang::IBlob> diag;
                if (linked->getEntryPointCode(0, 0, code.writeRef(), diag.writeRef()) != SLANG_OK ||
                    !code)
                {
                    return;
                }
                outputs[i] = String((const char*)code->getBufferPointer());
                succeeded[i] = 1;
            }));
    }
    go.store(true, std::memory_order_release);
    for (auto& t : threads)
        t.join();

    for (int i = 0; i < kThreadCount; i++)
    {
        SLANG_CHECK(succeeded[i] != 0);
        SLANG_CHECK(outputs[i] == outputs[0]);
    }
    SLANG_CHECK(outputs[0].getLength() > 0);
    Index materializedDuringCodegen = 0;
    for (auto global : deferredBeforeCodegen)
    {
        if (!global->m_hasDeferredBody.load(std::memory_order_acquire))
            materializedDuringCodegen++;
    }
    SLANG_CHECK(materializedDuringCodegen > 0);
}

// Checks the two paths that decline deferral, and that declining changes nothing but cost.
//
// Deferral is skipped when the caller supplies no blob, and when the blob it supplies does
// not back the flat table's spans. The second is the one that matters: it stands between a
// caller passing the wrong buffer and a use-after-free surfacing somewhere unrelated.
//
// A containment check that stopped rejecting shows up here directly: the `Mismatched` case
// would then defer, and the loader-installed assertion below would fail.
SLANG_UNIT_TEST(irDeferralDeclinesWhenTheBlobDoesNotBackTheSpans, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    struct Case
    {
        BlobMode blobMode;
        const char* what;
        bool expectDeferral;
    };
    const Case cases[] = {
        {BlobMode::Matching, "matching blob", true},
        {BlobMode::Null, "no blob", false},
        {BlobMode::Mismatched, "mismatched blob", false},
    };

    Index referenceInstCount = 0;
    for (const Case& testCase : cases)
    {
        bool deferred = false;
        Index instCount = 0;
        _roundTripWithBlobMode(globalSession, testCase.blobMode, deferred, instCount);

        SLANG_CHECK_ABORT(instCount > 0);
        if (testCase.blobMode == BlobMode::Matching)
        {
            referenceInstCount = instCount;
            // Guards the premise: if deferral stopped happening for the matching blob, the
            // other two cases would agree with it trivially and prove nothing.
            SLANG_CHECK(deferred == testCase.expectDeferral);
        }
        else
        {
            SLANG_CHECK(!deferred);
            // The whole point of the fallback: declining costs time, never contents.
            SLANG_CHECK(instCount == referenceInstCount);
        }
    }
}


// Checks that a lazily loaded module is not kept alive by its own deferred-body loader.
//
// The module owns the loader (`IRModule::m_deferredBodyLoader` is a `RefPtr`), so anything
// the loader holds back to the module closes a cycle: `IRModule -> FlatModuleDecoder ->
// IRModule`. That is why the decoder keeps a raw `IRModule*` and deliberately does not
// reference the `IRSerialReadContext`, which does hold a `RefPtr` to the module.
//
// Such a cycle is invisible to LeakSanitizer in the shapes CI runs -- the module stays
// reachable from a live global session until the process exits, so there is nothing
// unreachable to report -- and invisible to peak-RSS measurement, which loads once and
// exits. What does show it is asking the module how many references it has: after the
// round trip, the only one should be the caller's.
SLANG_UNIT_TEST(irDeferredBodyLoaderDoesNotRetainItsModule, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    Session* session = static_cast<Session*>(globalSession.get());

    RefPtr<IRModule> original = IRModule::create(session);
    {
        IRBuilder builder(original);
        builder.setInsertInto(original->getModuleInst());
        IRInst* func = builder.createFunc();
        builder.addNameHintDecoration(func, UnownedStringSlice("retainProbe"));
        builder.setInsertInto(func);
        builder.emitBlock();
        builder.emitReturn();
    }

    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> reloaded;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(_roundTripModule(original, session, blob, reloaded)));
    SLANG_CHECK_ABORT(reloaded != nullptr);

    // Guards the premise: with no loader installed there is no cycle to have.
    SLANG_CHECK(reloaded->getDeferredBodyLoader() != nullptr);

    // `reloaded` is the only thing that should still hold this module. A loader that
    // retained its module, or a decoder that kept the read context alive, reads as 2+.
    SLANG_CHECK(reloaded->debugGetReferenceCount() == 1);
}

// Checks the suffix rule: a decoration that appears *after* a body instruction belongs to
// the deferred body, not to the eager skeleton.
//
// The region map decides the eager/deferred cut for both allocation and decoding.
// `_computeDeferralRegions` marks a depth-2 instruction eager only while no body child has
// been seen (`inEagerDecoration = !inBody && isDecoration`), and `decodeInst` records the
// deferred body as "the last n children" from the first non-eager child in that map.
// This suffix-shaped rule leaves a trailing decoration in the deferred body.
//
// If they ever disagree -- the scan calling a trailing decoration eager while `decodeInst`
// still counts it inside the body -- the instruction is allocated by the load walk, linked
// into the child list, and then decoded and linked a *second* time by
// `materializeDeferredBody`, corrupting its `prev`/`next` and the parent's `last`. Nothing
// asserts, because `readInstRef` still resolves every operand.
//
// No shader produces this shape: `IRBuilder::addDecoration` inserts at the head, so a
// global's decorations are always contiguous at the front. The module is therefore built
// directly, for the same reason `irDeferredBodyKeepsDecorationChildren` is -- a
// shader-driven test would pass whether the rule held or not.
SLANG_UNIT_TEST(irDeferredBodyTreatsATrailingDecorationAsBody, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    const TrailingDecorationResult result = _roundTripTrailingDecoration(globalSession);

    // Guards the premise: the built shape really is
    // [leading decoration, block, trailing decoration].
    SLANG_CHECK_ABORT(result.expectedChildCount == 3);
    SLANG_CHECK_ABORT(result.expectedBodyInsts > 0);

    // Guards the premise: an eager load has nothing deferred, so it says nothing here.
    SLANG_CHECK(result.bodyWasDeferred);

    // Decoded once, in order: a double-decode shows up as a child count that disagrees
    // with the module the round trip started from.
    SLANG_CHECK(result.actualChildCount == result.expectedChildCount);
    SLANG_CHECK(result.actualBodyInsts == result.expectedBodyInsts);
    SLANG_CHECK(result.trailingDecorationIsLastChild);

    // And the decoration walk still ends at the first non-decoration rather than running
    // on into the body to collect the trailing one.
    SLANG_CHECK(result.walkedDecorations == 1);
}

// Checks that deferral declines when an eager instruction references another global's body.
//
// `_deferralRegionsAreClosed` exists to catch exactly this: an operand crossing from the
// eager skeleton into a deferred body, or from one body into another, would resolve
// against a slot the load walk left empty and trip the release assert in `readInstRef` --
// aborting the whole compile, far from the cause. Rather than abort, the load declines
// deferral and proceeds eagerly, the same response the blob-containment guard gives.
//
// The invariant that makes deferral sound was measured over the builtin modules, and
// `IRBuilder` does not produce a violating shape, so nothing exercised the guard: the
// existing fallback test covers a null blob and a mismatched blob, neither of which is a
// cross-region operand. This builds one directly.
//
// The control matters as much as the case. Without it a green result could mean the guard
// fired, or merely that this module never deferred for some unrelated reason -- so the
// same module is round-tripped without the cross-region edge and must install a loader.
SLANG_UNIT_TEST(irDeferralDeclinesOnACrossRegionReference, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    const CrossRegionResult control = _roundTripCrossRegion(globalSession, false);
    const CrossRegionResult crossing = _roundTripCrossRegion(globalSession, true);

    // Guards the premise: without the offending edge this module does defer, so a decline
    // below is caused by the edge and not by the module's shape.
    SLANG_CHECK_ABORT(control.expectedInstCount > 0);
    SLANG_CHECK_ABORT(crossing.expectedInstCount > 0);
    SLANG_CHECK(control.loaderInstalled);

    // The guard fired: no loader, so every body was materialized during the load.
    SLANG_CHECK(!crossing.loaderInstalled);

    // And declining cost correctness nothing -- each module still round-tripped whole.
    // The two shapes differ, so each is compared against its own original.
    SLANG_CHECK(control.actualInstCount == control.expectedInstCount);
    SLANG_CHECK(crossing.actualInstCount == crossing.expectedInstCount);
}

// Checks that a mutation reaching a global whose body is still encoded neither destroys
// that body nor mistakes the decorations for the whole child list.
//
// Decoding a deferred body happens in exactly one kind of place: the accessors that hand
// back a link -- `getNextInst`, `getPrevInst`, `getFirstDecorationOrChild`,
// `getLastDecorationOrChild`. Nothing in the mutation path decodes, deliberately, and
// nothing exercised either half of that arrangement.
//
// Both halves fail silently. Decode too late -- read a neighbour off an undecoded parent,
// then decode in the middle of the splice -- and the last decoration's `next` reads as
// null, the splice republishes itself as the parent's last child, and the body decoded a
// moment earlier is orphaned with no crash and no diagnostic; that is the shape this test
// was written against, and removing the decode from `getNextInst`/`getPrevInst` while
// leaving one in `_insertAt` makes it fail. Never decode at all and the body survives, but
// `insertAtEnd` appends after the last *decoration* instead of after the body, which is
// why the position of the spliced block is checked and not only the body's size.
//
// Built rather than compiled, for the reason the neighbouring tests give: the mutation has
// to run inside the window where the body is still encoded, and reaching that window
// through a compile means racing whichever pass decodes first.
SLANG_UNIT_TEST(irDeferredBodySurvivesMutationOfItsParent, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    struct Case
    {
        DeferredParentMutation mutation;
        /// The global's children afterwards, and where the spliced block belongs among
        /// them: at the head for a splice after the last decoration, and past the body --
        /// not in front of it -- for an append.
        Index expectedChildCount;
        Index expectedSplicedChildIndex;
        Index expectedDecorationCount;
    };
    static const Case kCases[] = {
        {DeferredParentMutation::InsertAfterLastDecoration, 2, 0, 1},
        {DeferredParentMutation::InsertAtEnd, 2, 1, 1},
        {DeferredParentMutation::RemoveLastDecoration, 1, -1, 0},
    };

    for (const auto& testCase : kCases)
    {
        const DeferredParentMutationResult result =
            _mutateGlobalWithDeferredBody(globalSession, testCase.mutation);

        // Guards the premise: with no body to lose, every check below holds trivially.
        SLANG_CHECK_ABORT(result.expectedBodyInsts > 0);
        // Guards the premise: an eager load has nothing still encoded when the mutation
        // runs, so it would say nothing about any of this.
        SLANG_CHECK(result.bodyWasDeferred);

        SLANG_CHECK(result.actualBodyInsts == result.expectedBodyInsts);
        SLANG_CHECK(result.childCount == testCase.expectedChildCount);
        SLANG_CHECK(result.splicedChildIndex == testCase.expectedSplicedChildIndex);
        SLANG_CHECK(result.decorationCount == testCase.expectedDecorationCount);
    }
}

SLANG_UNIT_TEST(irDeferredBodyPreservesForwardReferences, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    auto session = static_cast<Session*>(globalSession.get());
    auto original = _createForwardReferenceModule(session);
    ComPtr<ISlangBlob> blob;
    RefPtr<IRModule> loaded;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(_roundTripModule(original, session, blob, loaded)));
    auto func = _findFixtureFunction(loaded);
    SLANG_CHECK_ABORT(func && func->m_hasDeferredBody.load());
    auto entry = func->getFirstBlock();
    SLANG_CHECK_ABORT(entry);
    auto target = entry->getNextBlock();
    SLANG_CHECK_ABORT(target && !target->getNextBlock());
    auto branch = entry->getTerminator();
    SLANG_CHECK_ABORT(branch && branch->getOp() == kIROp_UnconditionalBranch);
    SLANG_CHECK_ABORT(branch->getOperandCount() == 2);
    SLANG_CHECK(branch->getOperand(0) == target);
    auto argument = as<IRFloatLit>(branch->getOperand(1));
    SLANG_CHECK_ABORT(argument);
    SLANG_CHECK(argument->value.floatVal == -3.25);
    auto param = target->getFirstParam();
    SLANG_CHECK_ABORT(param);
    auto sum = param->getNextInst();
    SLANG_CHECK_ABORT(sum && sum->getOp() == kIROp_Add);
    SLANG_CHECK(sum->getOperand(0) == param);
    auto returnInst = target->getTerminator();
    SLANG_CHECK_ABORT(returnInst && returnInst->getOperandCount() == 1);
    SLANG_CHECK(returnInst->getOperand(0) == sum);
}

SLANG_UNIT_TEST(irDeferredBodyMatchesEagerContents, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    auto session = static_cast<Session*>(globalSession.get());
    auto original = _createForwardReferenceModule(session);
    const BlobMode modes[] = {BlobMode::Matching, BlobMode::Null, BlobMode::Mismatched};
    for (auto mode : modes)
    {
        ComPtr<ISlangBlob> expected;
        RefPtr<IRModule> loaded;
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(_roundTripModule(original, session, expected, loaded, mode)));
        auto func = _findFixtureFunction(loaded);
        SLANG_CHECK_ABORT(func);
        SLANG_CHECK(func->m_hasDeferredBody.load() == (mode == BlobMode::Matching));
        ComPtr<ISlangBlob> actual;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(_serializeModule(loaded, actual)));
        SLANG_CHECK(_serializedContentsMatch(expected, actual));
    }
}

SLANG_UNIT_TEST(irDeferredBodyReserializesWithoutFirstTouch, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    auto session = static_cast<Session*>(globalSession.get());
    auto original = _createForwardReferenceModule(session);
    ComPtr<ISlangBlob> firstBlob;
    RefPtr<IRModule> firstLoad;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(_roundTripModule(original, session, firstBlob, firstLoad)));
    auto func = _findFixtureFunction(firstLoad);
    SLANG_CHECK_ABORT(func && func->m_hasDeferredBody.load());

    // The writer must be the first body reader. No traversal or content comparison goes
    // between the deferred-flag assertion and this second serialization.
    ComPtr<ISlangBlob> secondBlob;
    RefPtr<IRModule> secondLoad;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(_roundTripModule(firstLoad, session, secondBlob, secondLoad)));
    SLANG_CHECK(!func->m_hasDeferredBody.load());
    SLANG_CHECK(_serializedContentsMatch(firstBlob, secondBlob));
    auto secondFunc = _findFixtureFunction(secondLoad);
    SLANG_CHECK_ABORT(secondFunc && secondFunc->m_hasDeferredBody.load());
    ComPtr<ISlangBlob> finalBlob;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(_serializeModule(secondLoad, finalBlob)));
    SLANG_CHECK(_serializedContentsMatch(firstBlob, finalBlob));
}
