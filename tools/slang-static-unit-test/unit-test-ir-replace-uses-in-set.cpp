// Tests that replacing an inst puts a set back into canonical form when the replacement changes
// more than one element of the set.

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

} // namespace

// Both elements of the set use `oldType`, and the types that they turn into exist already, so one
// replacement changes both elements.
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
