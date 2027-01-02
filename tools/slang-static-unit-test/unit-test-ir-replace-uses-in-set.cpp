// Tests that `replaceUsesWith` keeps sets canonical when it changes several elements of a set, or
// nested sets.

#include "slang/slang-session.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

IRTypeSet* makeTypeSet(IRBuilder& builder, IRInst* a, IRInst* b)
{
    HashSet<IRInst*> elements;
    elements.add(a);
    elements.add(b);
    return cast<IRTypeSet>(builder.getSet(kIROp_TypeSet, elements));
}

// Replaces `%old` in two nested sets:
//
//     %inner = TypeSet(Tuple(%old, Float), Tuple(%old, Int))
//     %outer = TypeSet(UntaggedUnion(%inner), Tuple(%old, UInt))
//
// Updating `%inner` changes `%outer` again, so the tests cover both update orders.
//
void checkReplaceInNestedSets(UnitTestContext* unitTestContext, bool findInnerSetFirst)
{
    StaticUnitTestEnv env(unitTestContext);
    RefPtr<IRModule> module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module.get());
    builder.setInsertInto(module.get());

    auto oldType = builder.createStructType();
    auto newType = builder.createStructType();
    auto floatType = builder.getFloatType();
    auto intType = builder.getIntType();
    auto uintType = builder.getUIntType();

    // Uses are visited from newest to oldest, so creating this tuple first finds `%outer` last.
    if (findInnerSetFirst)
        builder.getTupleType(oldType, uintType);

    // Sets are ordered by unique ID. The new tuples get theirs in the opposite order, so `%inner`
    // is not canonical after the replacement.
    builder.getUniqueID(builder.getTupleType(oldType, floatType));
    builder.getUniqueID(builder.getTupleType(oldType, intType));
    builder.getUniqueID(builder.getTupleType(newType, intType));
    builder.getUniqueID(builder.getTupleType(newType, floatType));

    auto makeNestedSets = [&](IRType* type)
    {
        auto innerSet = makeTypeSet(
            builder,
            builder.getTupleType(type, floatType),
            builder.getTupleType(type, intType));
        return makeTypeSet(
            builder,
            builder.getUntaggedUnionType(innerSet),
            builder.getTupleType(type, uintType));
    };

    auto var = builder.createGlobalVar(builder.getUntaggedUnionType(makeNestedSets(oldType)));
    auto expectedSet = makeNestedSets(newType);

    oldType->replaceUsesWith(newType);

    auto storedType = cast<IRPtrTypeBase>(var->getDataType())->getValueType();
    auto unionType = as<IRUntaggedUnionType>(storedType);
    SLANG_CHECK_ABORT(unionType);
    SLANG_CHECK(unionType->getSet() == expectedSet);
}

} // namespace

// The types that the elements turn into exist already, so one replacement changes both elements.
SLANG_UNIT_TEST(irReplaceUsesWithChangesTwoElementsOfSet, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    RefPtr<IRModule> module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module.get());
    builder.setInsertInto(module.get());

    auto oldType = builder.createStructType();
    auto newType = builder.createStructType();
    auto floatType = builder.getFloatType();
    auto intType = builder.getIntType();

    auto set = makeTypeSet(
        builder,
        builder.getTupleType(oldType, floatType),
        builder.getTupleType(oldType, intType));
    auto var = builder.createGlobalVar(builder.getUntaggedUnionType(set));

    auto expectedSet = makeTypeSet(
        builder,
        builder.getTupleType(newType, floatType),
        builder.getTupleType(newType, intType));

    oldType->replaceUsesWith(newType);

    auto storedType = cast<IRPtrTypeBase>(var->getDataType())->getValueType();
    auto unionType = as<IRUntaggedUnionType>(storedType);
    SLANG_CHECK_ABORT(unionType);
    SLANG_CHECK(unionType->getSet() == expectedSet);
}

SLANG_UNIT_TEST(irReplaceUsesWithChangesNestedSetsInnerFirst, NoRenderApi)
{
    checkReplaceInNestedSets(unitTestContext, true);
}

// This order crashes if updating the inner set does not share the list that holds the outer set.
SLANG_UNIT_TEST(irReplaceUsesWithChangesNestedSetsOuterFirst, NoRenderApi)
{
    checkReplaceInNestedSets(unitTestContext, false);
}
