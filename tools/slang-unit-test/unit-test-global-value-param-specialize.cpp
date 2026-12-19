// unit-test-global-value-param-specialize.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stdio.h>
#include <string.h>

using namespace Slang;

// A `__generic_value_param` value argument supplied through the API is coerced
// to the parameter's declared type when the module records it
// (`Module::_validateSpecializationArgsImpl`), so an unsuffixed literal folds
// the same way it would in source: `70000` for a `uint16_t` parameter wraps to
// the param-typed constant `4464`. The compile-request route used here
// (`spSetGlobalGenericArgs`) is the one live route to that validation: the
// `SpecializationArg::fromExpr` route for a module value parameter fails with
// a pre-existing E38009, because the module branch reads only the
// pre-extracted argument value, and no `.slang` test harness input drives a
// value argument for a module-scope parameter. This test pins the live route
// end-to-end: the type-divergent literal must validate, specialize, and
// compile without error.
SLANG_UNIT_TEST(globalValueParamSpecialize)
{
    const char* testSource = R"(
        __generic_value_param kSize : uint16_t = 16;

        RWStructuredBuffer<uint> outputBuffer;

        [shader("compute")]
        [numthreads(1, 1, 1)]
        void computeMain(uint3 tid : SV_DispatchThreadID)
        {
            outputBuffer[tid.x] = tid.x + 16u;
        }
        )";

    auto session = spCreateSession();
    auto request = spCreateCompileRequest(session);
    spAddCodeGenTarget(request, SLANG_SPIRV);
    int tuIndex = spAddTranslationUnit(request, SLANG_SOURCE_LANGUAGE_SLANG, "tu1");
    spAddTranslationUnitSourceString(request, tuIndex, "m.slang", testSource);
    spAddEntryPoint(request, tuIndex, "computeMain", SLANG_STAGE_COMPUTE);

    // The unsuffixed literal folds with its own `Int` type, which differs from
    // the parameter's declared `uint16_t`; the coercion under test runs when
    // the module validates and records the argument.
    char const* globalGenericArgs[] = {"70000"};
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(spSetGlobalGenericArgs(request, 1, globalGenericArgs)));

    auto compileResult = spCompile(request);
    if (SLANG_FAILED(compileResult))
    {
        ComPtr<slang::IBlob> diagnostics;
        spGetDiagnosticOutputBlob(request, diagnostics.writeRef());
        if (diagnostics && diagnostics->getBufferPointer())
            fprintf(stderr, "COMPILE DIAG: %s\n", (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(compileResult));

    spDestroyCompileRequest(request);
    spDestroySession(session);
}
