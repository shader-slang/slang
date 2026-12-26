// Tests that IR specialization reconsiders the users of a folded instruction correctly when the
// fold itself removes one of those users from the module.

#include "compiler-core/slang-diagnostic-sink.h"
#include "slang/ir-passes/slang-ir-specialize.h"
#include "slang/slang-module.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Consider a function that holds `%e = getTupleElement(TypePack(float, float), 0)` and an
// annotation `Annotation(%e, DifferentialType, double)`, while module scope already holds
// `Annotation(float, DifferentialType, double)`. Specialization folds `%e` to `float`, which makes
// the local annotation a duplicate that `replaceUsesWith` deallocates. The specializer must still
// finish the fold and reconsider the remaining users without touching the removed annotation.
//
// This shape arises when the annotations of an `each T` pattern are cloned into an `expand` body
// for each element, and the pack is then specialized to concrete types.
SLANG_UNIT_TEST(irSpecializeFoldSurvivesDeduplicatedAnnotationUser, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto targetModule = env.checkModuleFromSource("specializeFoldTarget", "");
    SLANG_CHECK_ABORT(targetModule);
    auto linkage = targetModule->getLinkage();
    SLANG_CHECK_ABORT(linkage->targets.getCount() == 1);
    auto targetProgram = targetModule->getTargetProgram(linkage->targets[0]);

    IRFixtureBuilder fixture(env.getSessionImpl());
    IRModule* module = fixture.getModule();
    IRBuilder builder(module);
    builder.setInsertInto(module);

    auto floatType = builder.getFloatType();
    auto annotationValue = builder.getDoubleType();
    builder.addAnnotation(floatType, AnnotationKind::DifferentialType, annotationValue);

    IRFunc* func = builder.createFunc();
    func->setFullType(builder.getFuncType(0, nullptr, builder.getVoidType()));
    builder.addNameHintDecoration(func, UnownedStringSlice("foldTupleElement"));
    builder.addKeepAliveDecoration(func);
    builder.setInsertInto(func);
    auto block = builder.emitBlock();

    IRType* packTypes[] = {floatType, floatType};
    auto pack = builder.getTypePack(2, packTypes);
    // The `IRInst*` index overload keeps the `getTupleElement` unfolded, so the specializer is the
    // one that folds it.
    auto element = builder.emitGetTupleElement(
        builder.getTypeKind(),
        pack,
        builder.getIntValue(builder.getIntType(), 0));
    builder.addAnnotation(element, AnnotationKind::DifferentialType, annotationValue);
    builder.emitReturn();

    // The local annotation is the first use of `element`, which is the use a walk over the stale
    // use list would read first.
    SLANG_CHECK_ABORT(element->firstUse);
    auto localAnnotation = as<IRAnnotation>(element->firstUse->getUser());
    SLANG_CHECK_ABORT(localAnnotation);
    SLANG_CHECK_ABORT(localAnnotation->getParent() == block);

    DiagnosticSink sink;
    specializeModule(module, targetProgram, &sink, SpecializationOptions());
    SLANG_CHECK(sink.getErrorCount() == 0);

    // The fold removed both the `getTupleElement` and the duplicate annotation, leaving only the
    // return in the function body.
    SLANG_CHECK(as<IRReturn>(block->getFirstOrdinaryInst()) != nullptr);
}
