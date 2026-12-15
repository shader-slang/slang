// unit-test-builtin-arithmetic.cpp
#include "slang/slang-global-session.h"
#include "slang/slang-internal.h"
#include "slang/slang-module.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(builtinArithmeticInterfaceLookup, NoRenderApi)
{
    if (!slang_getEmbeddedCoreModule())
    {
        SLANG_IGNORE_TEST;
    }

    // Other tests may have populated the shared session's caches already.
    // Start with a fresh core so we exercise the first lookup of each interface.
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(slang::createGlobalSession(global.writeRef())));
    auto session = static_cast<Session*>(global.get());
    auto core = session->getBuiltinModule(slang::BuiltinModuleName::Core);
    SLANG_CHECK_ABORT(core);
    auto moduleDecl = core->getModuleDecl();
    SLANG_CHECK_ABORT(moduleDecl->isUsingOnDemandDeserializationForDirectMembers());

    // Checking arithmetic on a generic type queries all three interfaces.
    // After these lookups, the core module should still load its direct members on demand.
    auto builder = session->getSharedASTBuilder();
    SLANG_CHECK(builder->getBuiltinIntegerInterfaceType());
    SLANG_CHECK(builder->getBuiltinFloatingPointInterfaceType());
    SLANG_CHECK(builder->getBuiltinLogicalInterfaceType());
    SLANG_CHECK(moduleDecl->isUsingOnDemandDeserializationForDirectMembers());
}
