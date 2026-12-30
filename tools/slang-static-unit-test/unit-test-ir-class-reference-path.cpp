#include "compiler-core/slang-diagnostic-sink.h"
#include "slang/ir-passes/slang-ir-check-class-reference-initialization.h"
#include "slang/ir/slang-ir-validate.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Consider a Pair with two Box fields. Both paths end in the same key for
// Box.item, but writing pair.left.item leaves pair.right.item unassigned.
// Supply the paths directly so we can test the pass independently of lowering.
SLANG_UNIT_TEST(classReferenceAssignmentUsesFullPath, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    RefPtr<IRModule> module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module.get());
    builder.setInsertInto(module.get());
    auto counter = builder.getClassRefType(builder.createClassDataType());

    auto box = builder.createStructType();
    auto item = builder.createStructKey();
    builder.createStructField(box, item, counter);

    auto pair = builder.createStructType();
    auto left = builder.createStructKey();
    auto right = builder.createStructKey();
    builder.createStructField(pair, left, box);
    builder.createStructField(pair, right, box);

    auto func = builder.createFunc();
    IRType* types[] = {builder.getOutParamType(pair), counter};
    func->setFullType(builder.getFuncType(2, types, builder.getVoidType()));
    builder.setInsertInto(func);
    builder.emitBlock();
    auto dest = builder.emitParam(types[0]);
    auto value = builder.emitParam(counter);
    builder.addDecoration(dest, kIROp_HoldsClassReferenceDecoration, left, item);
    builder.addDecoration(dest, kIROp_HoldsClassReferenceDecoration, right, item);

    auto leftAddr = builder.emitFieldAddress(dest, left);
    builder.emitStore(builder.emitFieldAddress(leftAddr, item), value);
    auto ret = builder.emitReturn();

    DiagnosticSink validation;
    validateIRModule(module.get(), &validation);
    SLANG_CHECK_ABORT(validation.getErrorCount() == 0);

    DiagnosticSink partial;
    checkClassReferenceInitialization(module.get(), &partial);
    SLANG_CHECK(partial.getErrorCount() == 1);
    SLANG_CHECK(partial.outputBuffer.getUnownedSlice().indexOf(toSlice("error[E41042]")) >= 0);

    // The second store completes the same output parameter.
    builder.setInsertBefore(ret);
    auto rightAddr = builder.emitFieldAddress(dest, right);
    builder.emitStore(builder.emitFieldAddress(rightAddr, item), value);
    validateIRModule(module.get(), &validation);
    SLANG_CHECK_ABORT(validation.getErrorCount() == 0);

    DiagnosticSink complete;
    checkClassReferenceInitialization(module.get(), &complete);
    SLANG_CHECK(complete.getErrorCount() == 0);
}

// Model an out pair containing Box<int> and Box<Counter>. Both specializations
// share the field key for Box.item, but only the second item holds a reference.
SLANG_UNIT_TEST(deferredClassReferenceUsesSpecializedFieldType, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    RefPtr<IRModule> module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module.get());
    builder.setInsertInto(module.get());
    auto counter = builder.getClassRefType(builder.createClassDataType());
    auto item = builder.createStructKey();
    auto scalarBox = builder.createStructType();
    auto classBox = builder.createStructType();
    builder.createStructField(scalarBox, item, builder.getIntType());
    builder.createStructField(classBox, item, counter);

    auto pair = builder.createStructType();
    auto first = builder.createStructKey();
    auto second = builder.createStructKey();
    builder.addNameHintDecoration(first, UnownedStringSlice("first"));
    builder.addNameHintDecoration(second, UnownedStringSlice("second"));
    builder.addNameHintDecoration(item, UnownedStringSlice("item"));
    builder.createStructField(pair, first, scalarBox);
    builder.createStructField(pair, second, classBox);

    auto func = builder.createFunc();
    IRType* types[] = {builder.getOutParamType(pair)};
    func->setFullType(builder.getFuncType(1, types, builder.getVoidType()));
    builder.setInsertInto(func);
    auto block = builder.emitBlock();
    auto param = builder.emitParam(types[0]);
    builder.addNameHintDecoration(param, UnownedStringSlice("pair"));
    builder.addDecoration(param, kIROp_MayHoldClassReferenceDecoration, first, item);
    builder.addDecoration(param, kIROp_MayHoldClassReferenceDecoration, second, item);
    // E41042 names the unassigned field in its source annotation. Give the
    // return a location so the sink renders that annotation with the headline.
    SourceManager sourceManager;
    sourceManager.initialize(nullptr, nullptr);
    auto file =
        sourceManager.createSourceFileWithString(PathInfo::makeFromString("test.slang"), "return;");
    auto view = sourceManager.createSourceView(file, nullptr, SourceLoc());
    builder.emitReturn()->sourceLoc = view->getRange().begin;

    // Have the first pass create the checks using the generic field paths.
    // The concrete storage type above stands in for specialization's result.
    DiagnosticSink sink(&sourceManager, nullptr);
    checkClassReferenceInitialization(module.get(), &sink);
    validateIRModule(module.get(), &sink);
    SLANG_CHECK_ABORT(sink.getErrorCount() == 0);

    auto countChecks = [&]()
    {
        Index count = 0;
        for (auto inst : block->getChildren())
            if (as<IRDeferredClassReferenceCheck>(inst))
                count++;
        return count;
    };
    SLANG_CHECK_ABORT(countChecks() == 2);
    checkSpecializedClassReferenceInitialization(module.get(), &sink);
    SLANG_CHECK(countChecks() == 0);
    SLANG_CHECK(sink.getErrorCount() == 1);
    auto diagnostics = sink.outputBuffer.getUnownedSlice();
    SLANG_CHECK(diagnostics.indexOf(toSlice("error[E41042]")) >= 0);
    SLANG_CHECK(diagnostics.indexOf(toSlice("out parameter 'pair.second.item'")) >= 0);
}
