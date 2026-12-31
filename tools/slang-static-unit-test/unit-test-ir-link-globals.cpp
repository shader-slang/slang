// Index an ordinary module, invalidate its linker cache, and check that the rebuilt
// list of required globals preserves module order. This tests the cache before linking.
#include "slang/ir/slang-ir-insts.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(irLinkRequiredGlobals, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());

    // A module with ordinary definitions has no unconditional clone roots.
    builder.createFunc();
    module->_ensureLinkingInfo();
    SLANG_CHECK(module->_getLinkingInfo()->getRequiredGlobals().getCount() == 0);

    module->_invalidateLinkingInfo();
    auto source = builder.emitDebugSource(UnownedStringSlice("a.slang"), {}, false);
    auto unit = builder.emitDebugCompilationUnit(source);
    auto param = builder.emitGlobalGenericParam(builder.getTypeKind());
    auto binding = builder.emitBindGlobalGenericParam(param, builder.getFloatType());
    auto id = builder.emitDebugBuildIdentifier(UnownedStringSlice("build"), 0);

    // The builder can hoist globals. Cloning must follow actual module order.
    List<IRInst*> expected;
    for (auto inst : module->getGlobalInsts())
        if (inst == source || inst == unit || inst == binding || inst == id)
            expected.add(inst);
    SLANG_CHECK_ABORT(expected.getCount() == 4);

    auto info = module->_getOrCreateLinkingInfo();
    SLANG_CHECK(module->_getLinkingInfo() == info);
    auto roots = info->getRequiredGlobals();
    SLANG_CHECK_ABORT(roots.getCount() == expected.getCount());
    for (Index i = 0; i < roots.getCount(); ++i)
        SLANG_CHECK(roots[i] == expected[i]);
}
