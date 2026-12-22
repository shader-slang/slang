// unit-test-llvm-shared-library.cpp

#include "core/slang-math.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <fenv.h>
#include <math.h>

#if SLANG_PROCESSOR_X86_64
#include <xmmintrin.h>
#endif

using namespace Slang;

// Compiles `source` to a host shared library with the LLVM backend, and returns the library after
// loading it. The test is ignored if the LLVM backend or the C++ compiler of the host, which
// links the image, is not available.
static ComPtr<ISlangSharedLibrary> loadLLVMSharedLibrary(
    UnitTestContext* unitTestContext,
    const char* moduleName,
    const char* source)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_SHARED_LIBRARY;

    // The library is compiled without optimization, so that the initializer of a global variable
    // stays in the global constructor. With optimization, LLVM evaluates the initializer at
    // compile time in an image that registers its constructor in `llvm.global_ctors`, and
    // `llvmSharedLibraryExports` would pass even when nothing runs the constructor.
    slang::CompilerOptionEntry options[2] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::Optimization;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = int(SLANG_OPTIMIZATION_LEVEL_NONE);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    const String path = String(moduleName) + ".slang";
    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        moduleName,
        path.getBuffer(),
        source,
        diagnostics.writeRef()));
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> sharedLibrary;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, sharedLibrary.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);
    return sharedLibrary;
}

// The LLVM backend produces a host shared library by linking the object code that it emits. A
// host that loads the library finds the `export` functions in the export table of the image, and
// the initializers of the global variables have run by the time the load returns.
SLANG_UNIT_TEST(llvmSharedLibraryExports, NoRenderApi)
{
    // `gBase` has an initializer that is not a constant, so `addBase` returns the right value
    // only when the library has run its global initializers while it was loaded. `scale` calls a
    // function of the C library, which the image has to resolve without the host's help. The
    // function is `cos`, which LLVM calls in the C library. LLVM computes a function such as
    // `floor` with an instruction on some targets, AArch64 for one, and then calls nothing.
    // `isEmittedByLLVM` tells whether the LLVM backend emitted the library: the C++ backend
    // builds a library that passes the other checks.
    const char* source = R"(
        export __extern_cpp int isEmittedByLLVM()
        {
            __target_switch
            {
            case llvm:
                return 1;
            case cpp:
                return 0;
            }
        }

        int computeBase()
        {
            return 40;
        }

        static int gBase = computeBase();

        export __extern_cpp int addBase(int x)
        {
            return x + gBase;
        }

        export __extern_cpp float scale(float x)
        {
            return cos(x) * 2.0f;
        }
        )";

    ComPtr<ISlangSharedLibrary> sharedLibrary =
        loadLLVMSharedLibrary(unitTestContext, "llvmSharedLibraryExports", source);

    typedef int (*IsEmittedByLLVMFunc)();
    typedef int (*AddBaseFunc)(int);
    typedef float (*ScaleFunc)(float);

    auto isEmittedByLLVM = (IsEmittedByLLVMFunc)sharedLibrary->findFuncByName("isEmittedByLLVM");
    auto addBase = (AddBaseFunc)sharedLibrary->findFuncByName("addBase");
    auto scale = (ScaleFunc)sharedLibrary->findFuncByName("scale");
    SLANG_CHECK_ABORT(isEmittedByLLVM != nullptr);
    SLANG_CHECK_ABORT(addBase != nullptr);
    SLANG_CHECK_ABORT(scale != nullptr);

    SLANG_CHECK(isEmittedByLLVM() == 1);
    SLANG_CHECK(addBase(2) == 42);
    SLANG_CHECK(scale(0.0f) == 2.0f);
}

// Where the processor has no instruction for a conversion of `half` or for a rounding to the even
// integer, the image calls a function of the C library, and on Windows the function comes from
// `slang-rt`. Such a function raises only the exceptions of the operation, and its result does
// not depend on a mode that the host has set for subnormal operands. A Slang program cannot set
// the mode or read the exception flags, so the host does both here.
SLANG_UNIT_TEST(llvmSharedLibraryFloatingPointEnvironment, NoRenderApi)
{
    const char* source = R"(
        export __extern_cpp float widenHalf(uint bits)
        {
            return float(bit_cast<half>(uint16_t(bits)));
        }

        export __extern_cpp float roundFloatToEven(float value)
        {
            return rint(value);
        }

        export __extern_cpp double roundDoubleToEven(double value)
        {
            return rint(value);
        }
        )";

    ComPtr<ISlangSharedLibrary> sharedLibrary =
        loadLLVMSharedLibrary(unitTestContext, "llvmSharedLibraryFloatingPointEnvironment", source);

    typedef float (*WidenHalfFunc)(unsigned int);
    typedef float (*RoundFloatFunc)(float);
    typedef double (*RoundDoubleFunc)(double);

    auto widenHalf = (WidenHalfFunc)sharedLibrary->findFuncByName("widenHalf");
    auto roundFloatToEven = (RoundFloatFunc)sharedLibrary->findFuncByName("roundFloatToEven");
    auto roundDoubleToEven = (RoundDoubleFunc)sharedLibrary->findFuncByName("roundDoubleToEven");
    SLANG_CHECK_ABORT(widenHalf != nullptr);
    SLANG_CHECK_ABORT(roundFloatToEven != nullptr);
    SLANG_CHECK_ABORT(roundDoubleToEven != nullptr);

    // An infinity is an integer, so its rounding is exact and raises no exception.
    feclearexcept(FE_ALL_EXCEPT);
    const float positiveFloat = roundFloatToEven(INFINITY);
    const float negativeFloat = roundFloatToEven(-INFINITY);
    const int floatExceptions = fetestexcept(FE_INVALID);
    const double positiveDouble = roundDoubleToEven(HUGE_VAL);
    const double negativeDouble = roundDoubleToEven(-HUGE_VAL);
    const int doubleExceptions = fetestexcept(FE_INVALID);
    SLANG_CHECK(positiveFloat == INFINITY && negativeFloat == -INFINITY);
    SLANG_CHECK(positiveDouble == HUGE_VAL && negativeDouble == -HUGE_VAL);
    SLANG_CHECK(floatExceptions == 0);
    SLANG_CHECK(doubleExceptions == 0);

#if SLANG_PROCESSOR_X86_64
    // In the mode of SSE that reads a subnormal operand as zero, a subnormal `half` still widens
    // to its value, which is a normal `float`. 0x0001 is the smallest subnormal, 2^-24, and
    // 0x83ff is the negative of the largest one, -1023 * 2^-24.
    const unsigned int kDenormalsAreZero = 0x0040;
    const unsigned int savedControl = _mm_getcsr();
    _mm_setcsr(savedControl | kDenormalsAreZero);
    const float smallest = widenHalf(0x0001);
    const float largest = widenHalf(0x83ff);
    _mm_setcsr(savedControl);
    SLANG_CHECK(unsigned(FloatAsInt(smallest)) == 0x33800000u);
    SLANG_CHECK(unsigned(FloatAsInt(largest)) == 0xb87fc000u);
#endif
}
