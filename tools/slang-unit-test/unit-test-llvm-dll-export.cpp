// unit-test-llvm-dll-export.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stdint.h>

using namespace Slang;

// A `[DllExport]` function of a module that the LLVM back end compiles has the signature that
// native code expects: a struct is a parameter or the result by value, as the C calling
// convention of the host passes it, and a `String` parameter is a pointer to bytes. This test
// loads such a module with the JIT, and calls its functions from the C++ code of the test,
// which the C++ compiler of the host compiles. The test `llvmDllExport` in
// `unit-test-llvm-dll-import.cpp` builds a library that exports such functions to a program.

namespace LLVMDllExportTest
{

// The C types of the values that the functions of the module take and return.

// A struct of 8 bytes that holds a floating-point value and an integer.
struct Small
{
    float a;
    int32_t b;
};

// A struct of 16 bytes that holds floating-point values only.
struct Double2
{
    double x;
    double y;
};

// A struct of 32 bytes, which no convention passes in registers.
struct Big
{
    float v[8];
};

// The struct of the elements of a `float3`, which is what native code sees of the vector.
struct Float3
{
    float x;
    float y;
    float z;
};

// The struct of the elements of a `float[4]`, which is what native code sees of the array.
struct FloatArray4
{
    float elements[4];
};

static const char kSource[] = R"(
// A struct of 8 bytes, a struct of 16 bytes, and a struct that no convention passes in
// registers.
struct Small { float a; int b; }
struct Double2 { double x; double y; }
struct Big { float v[8]; }

[DllExport]
export Small scaleSmall(Small value, int factor)
{
    Small result = { value.a * float(factor), value.b * factor };
    return result;
}

[DllExport]
export Double2 swapDouble2(Double2 value)
{
    Double2 result = { value.y, value.x };
    return result;
}

[DllExport]
export Big reverseBig(Big value)
{
    Big result;
    for (int i = 0; i < 8; i++)
        result.v[i] = value.v[7 - i];
    return result;
}

[DllExport]
export float3 crossFloat3(float3 a, float3 b)
{
    return cross(a, b);
}

// An array is a struct of its elements as a parameter, and leaves through an additional
// pointer at the end of the parameters as a result.
[DllExport]
export float sumArray(float values[4])
{
    return values[0] + values[1] * 2.0f + values[2] * 3.0f + values[3] * 4.0f;
}

[DllExport]
export int[3] makeArray(int first)
{
    int result[3] = { first, first * 2, first * 3 };
    return result;
}

[DllExport]
export void splitSmall(Small value, out float a, inout int b)
{
    a = value.a;
    b = b + value.b;
}

// The module makes a string with a copy of the bytes that `text` points to.
[DllExport]
export int countBytes(String text, int byte)
{
    let bytes = Ptr<uint8_t>(NativeString(text).getBuffer());
    int count = 0;
    for (int i = 0; i < text.length; i++)
    {
        if (int(bytes[i]) == byte)
            count++;
    }
    return count;
}

// A `NativeString` is the pointer to bytes on both sides.
[DllExport]
export NativeString echoText(NativeString text)
{
    return text;
}
)";

// Compiles the module at `optimizationLevel`, loads it with the JIT, and calls its functions.
static void checkExports(
    slang::IGlobalSession* globalSession,
    SlangOptimizationLevel optimizationLevel)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_HOST_CALLABLE;

    slang::CompilerOptionEntry options[2] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::Optimization;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = int(optimizationLevel);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmDllExportHostCallable",
        "llvmDllExportHostCallable.slang",
        kSource,
        diagnostics.writeRef()));
    if (!module && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> library;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, library.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);

    auto scaleSmall = (Small(*)(Small, int32_t))library->findFuncByName("scaleSmall");
    auto swapDouble2 = (Double2(*)(Double2))library->findFuncByName("swapDouble2");
    auto reverseBig = (Big(*)(Big))library->findFuncByName("reverseBig");
    auto crossFloat3 = (Float3(*)(Float3, Float3))library->findFuncByName("crossFloat3");
    auto sumArray = (float (*)(FloatArray4))library->findFuncByName("sumArray");
    auto makeArray = (void (*)(int32_t, int32_t*))library->findFuncByName("makeArray");
    auto splitSmall = (void (*)(Small, float*, int32_t*))library->findFuncByName("splitSmall");
    auto countBytes = (int32_t(*)(const char*, int32_t))library->findFuncByName("countBytes");
    auto echoText = (const char* (*)(const char*))library->findFuncByName("echoText");
    SLANG_CHECK_ABORT(scaleSmall && swapDouble2 && reverseBig && crossFloat3);
    SLANG_CHECK_ABORT(sumArray && makeArray && splitSmall && countBytes && echoText);

    const Small small = scaleSmall(Small{1.5f, -7}, 3);
    SLANG_CHECK(small.a == 4.5f && small.b == -21);

    const Double2 double2 = swapDouble2(Double2{0.125, -8.0});
    SLANG_CHECK(double2.x == -8.0 && double2.y == 0.125);

    Big big;
    for (int i = 0; i < 8; i++)
        big.v[i] = float(i) + 0.25f;
    const Big reversed = reverseBig(big);
    for (int i = 0; i < 8; i++)
        SLANG_CHECK(reversed.v[i] == big.v[7 - i]);

    const Float3 crossed = crossFloat3(Float3{1.0f, 0.0f, 0.0f}, Float3{0.0f, 2.0f, 0.0f});
    SLANG_CHECK(crossed.x == 0.0f && crossed.y == 0.0f && crossed.z == 2.0f);

    SLANG_CHECK(sumArray(FloatArray4{{1.0f, 0.5f, 2.0f, -1.0f}}) == 4.0f);

    int32_t array[3] = {0, 0, 0};
    makeArray(7, array);
    SLANG_CHECK(array[0] == 7 && array[1] == 14 && array[2] == 21);

    float a = 0.0f;
    int32_t b = 100;
    splitSmall(Small{2.5f, 11}, &a, &b);
    SLANG_CHECK(a == 2.5f && b == 111);

    // The bytes are in memory that the test changes after the call, which a string that the
    // module made from them does not depend on.
    char text[] = "a banana";
    SLANG_CHECK(countBytes(text, 'a') == 4);
    text[0] = 'b';
    SLANG_CHECK(countBytes(text, 'a') == 3);
    SLANG_CHECK(echoText(text) == text);
}

} // namespace LLVMDllExportTest

SLANG_UNIT_TEST(llvmDllExportHostCallable, NoRenderApi)
{
    using namespace LLVMDllExportTest;

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    // Without optimization, the function with the native signature calls the function that
    // converts the arguments, which calls the function of the module. With optimization, LLVM
    // inlines the three into one.
    checkExports(globalSession, SLANG_OPTIMIZATION_LEVEL_NONE);
    checkExports(globalSession, SLANG_OPTIMIZATION_LEVEL_HIGH);
}
