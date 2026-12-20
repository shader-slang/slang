// unit-test-llvm-dll-import.cpp

#include "core/slang-io.h"
#include "core/slang-platform.h"
#include "core/slang-process-util.h"
#include "core/slang-process.h"
#include "core/slang-string-escape-util.h"
#include "core/slang-string-util.h"
#include "core/slang-string.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// A program that the LLVM back end builds calls a `[DllImport]` function through the address
// that `slang-rt` finds in a library, and passes each value as the C calling convention of the
// host says. This test builds a library with the C++ back end, whose functions the C++ compiler
// of the host compiles, and a program with the LLVM back end that imports them. The program
// also imports functions of the C library of the host. A value survives a call only when both
// sides agree on the registers and on the memory that hold it.
//
// The library and the program are Slang code, so they share the text of the types, of the
// functions that make a value of each type from a seed, and of the functions that reduce a
// value to a checksum. The program compares the checksum of what an import returned or
// received with the checksum of the value that it makes from the same seed.

namespace LLVMDllImportTest
{

static const char kSharedSource[] = R"(
// The first four types have at most 8 bytes.
// A floating-point value and an integer in the same 8 bytes.
struct Small { float a; int b; }
// Integers only.
struct IntPair { int a; int b; }
// Three bytes, a size that no register has.
struct Bytes3 { int8_t a; int8_t b; int8_t c; }
// A `bool` beside integers that are narrower than `int`.
struct Flags { bool on; int8_t level; int16_t count; }

// The next four types have from 9 to 16 bytes.
// A float and an integer in the first 8 bytes, and a float alone in the rest.
struct FloatIntFloat { float a; int b; float c; }
// Floating-point values only.
struct Double2 { double x; double y; }
// Integers only.
struct Long2 { int64_t a; int64_t b; }
// One 8-byte part of each kind.
struct LongDouble { int64_t a; double b; }

// The last three types have more than 16 bytes.
// Integers only.
struct Long3 { int64_t a; int64_t b; int64_t c; }
// An array of more floats than any convention passes in registers.
struct Big { float v[8]; }
// A vector, an array and another struct inside a struct.
struct Nested { float3 dir; float scale; int ids[2]; Small inner; }

// A struct that points to a value of its own type.
struct ListNode { int value; ListNode* next; }

float2 make_float2(int seed) { return float2(float(seed) + 0.25f, float(seed) * 2.0f); }
double checksum_float2(float2 v) { return double(v.x) * 2.0 + double(v.y) * 3.0; }

float3 make_float3(int seed)
{
    return float3(float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f);
}
double checksum_float3(float3 v)
{
    return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0;
}

float4 make_float4(int seed)
{
    return float4(float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f, float(seed) * 0.5f);
}
double checksum_float4(float4 v)
{
    return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0 + double(v.w) * 7.0;
}

int3 make_int3(int seed) { return int3(seed, seed * 3, seed - 100); }
double checksum_int3(int3 v) { return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0; }

double3 make_double3(int seed)
{
    return double3(double(seed) + 0.125, double(seed) * 4.0, double(seed) - 2.5);
}
double checksum_double3(double3 v) { return v.x * 2.0 + v.y * 3.0 + v.z * 5.0; }

float2x2 make_float2x2(int seed)
{
    return float2x2(make_float2(seed), make_float2(seed + 3));
}
double checksum_float2x2(float2x2 v)
{
    return checksum_float2(v[0]) + checksum_float2(v[1]) * 11.0;
}

Small make_Small(int seed)
{
    Small v = { float(seed) + 0.5f, seed + 1 };
    return v;
}
double checksum_Small(Small v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

IntPair make_IntPair(int seed)
{
    IntPair v = { seed * 7, -seed };
    return v;
}
double checksum_IntPair(IntPair v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

Bytes3 make_Bytes3(int seed)
{
    Bytes3 v = { int8_t(seed), int8_t(-seed), int8_t(seed + 7) };
    return v;
}
double checksum_Bytes3(Bytes3 v)
{
    return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
}

Flags make_Flags(int seed)
{
    Flags v = { (seed % 2) == 1, int8_t(seed - 3), int16_t(seed * 100) };
    return v;
}
double checksum_Flags(Flags v)
{
    return double(v.on ? 2 : 0) + double(v.level) * 3.0 + double(v.count) * 5.0;
}

FloatIntFloat make_FloatIntFloat(int seed)
{
    FloatIntFloat v = { float(seed) + 0.5f, seed + 2, float(seed) * 4.0f };
    return v;
}
double checksum_FloatIntFloat(FloatIntFloat v)
{
    return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
}

Double2 make_Double2(int seed)
{
    Double2 v = { double(seed) + 0.125, double(seed) * 8.0 };
    return v;
}
double checksum_Double2(Double2 v) { return v.x * 3.0 + v.y * 5.0; }

Long2 make_Long2(int seed)
{
    Long2 v = { int64_t(seed) * int64_t(65536) * int64_t(65536), int64_t(seed) - 9 };
    return v;
}
double checksum_Long2(Long2 v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

LongDouble make_LongDouble(int seed)
{
    LongDouble v = { int64_t(seed) * int64_t(65536) * int64_t(65536) + 1, double(seed) * 0.5 };
    return v;
}
double checksum_LongDouble(LongDouble v) { return double(v.a) * 3.0 + v.b * 5.0; }

Long3 make_Long3(int seed)
{
    Long3 v = { int64_t(seed), int64_t(seed) * int64_t(65536) * int64_t(65536), int64_t(seed) - 11 };
    return v;
}
double checksum_Long3(Long3 v)
{
    return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
}

Big make_Big(int seed)
{
    Big v;
    for (int i = 0; i < 8; i++)
        v.v[i] = float(seed + i) * 0.25f;
    return v;
}
double checksum_Big(Big v)
{
    double sum = 0.0;
    for (int i = 0; i < 8; i++)
        sum += double(v.v[i]) * double(i + 1);
    return sum;
}

Nested make_Nested(int seed)
{
    Nested v;
    v.dir = make_float3(seed);
    v.scale = float(seed) * 2.0f;
    v.ids[0] = seed + 10;
    v.ids[1] = seed + 20;
    v.inner = make_Small(seed + 1);
    return v;
}
double checksum_Nested(Nested v)
{
    return checksum_float3(v.dir) + double(v.scale) * 11.0 + double(v.ids[0]) * 13.0 +
           double(v.ids[1]) * 17.0 + checksum_Small(v.inner) * 19.0;
}

// The checksum of the arguments of a call that has more of them than any convention has
// registers, so that some of them are on the stack.
double checksum_manyValues(
    Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
    IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n)
{
    return checksum_Small(a) + checksum_Double2(b) * 2.0 + double(c) * 3.0 +
           checksum_LongDouble(d) * 5.0 + checksum_float2(e) * 7.0 + checksum_Long3(f) * 11.0 +
           checksum_float4(g) * 13.0 + h * 17.0 + checksum_IntPair(i) * 19.0 +
           checksum_float3(j) * 23.0 + checksum_Big(k) * 29.0 + double(l) * 31.0 +
           checksum_Bytes3(m) * 37.0 + checksum_Nested(n) * 41.0;
}

// The checksum of narrow integers and a `bool`, which some conventions require the caller to
// extend to the width of a register.
int checksum_narrowValues(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e)
{
    return int(a) * 3 + int(b) * 5 + int(c) * 7 + int(d) * 11 + (e ? 13 : 0);
}
)";

// A type that the library returns and takes by value. A vector of at most 8 bytes is not in
// the list: the C++ back end declares a vector as a C++ class, which the Microsoft x64
// convention returns through a hidden pointer, and the LLVM back end as the C struct of its
// elements, which that convention returns in a register. The library only takes a `float2`.
#define SLANG_DLL_IMPORT_TYPES(X) \
    X(Small)                      \
    X(IntPair)                    \
    X(Bytes3)                     \
    X(Flags)                      \
    X(FloatIntFloat)              \
    X(Double2)                    \
    X(Long2)                      \
    X(LongDouble)                 \
    X(Long3)                      \
    X(Big)                        \
    X(Nested)                     \
    X(float3)                     \
    X(float4)                     \
    X(int3)                       \
    X(double3)                    \
    X(float2x2)

// ## The library, which the C++ back end builds

static const char kLibraryFuncs[] = R"(
#define TYPE_FUNCS(T) \
    [DllExport] export T libraryMake_##T(int seed) { return make_##T(seed); } \
    [DllExport] export double librarySum_##T(T value) { return checksum_##T(value); }

[DllExport] export double librarySum_float2(float2 value) { return checksum_float2(value); }

[DllExport]
export double librarySumManyValues(
    Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
    IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n)
{
    return checksum_manyValues(a, b, c, d, e, f, g, h, i, j, k, l, m, n);
}

[DllExport]
export void libraryFill(
    int seed, out Small small, inout float3 vector, out Nested nested, inout Big big)
{
    small = make_Small(seed);
    vector.y = vector.y + float(seed);
    nested = make_Nested(seed + 1);
    big.v[3] = big.v[3] + 1.0f;
}

[DllExport]
export int librarySumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e)
{
    return checksum_narrowValues(a, b, c, d, e);
}

[DllExport] export int8_t libraryNarrow8(int value) { return int8_t(value); }
[DllExport] export uint16_t libraryNarrow16(int value) { return uint16_t(value); }
[DllExport] export bool libraryIsOdd(int value) { return (value & 1) != 0; }

[DllExport] export int libraryTextLength(String text) { return text.length; }

[DllExport]
export int librarySumList(ListNode* head)
{
    int sum = 0;
    for (ListNode* node = head; node != nullptr; node = node->next)
        sum += node->value;
    return sum;
}
)";

#define SLANG_DLL_IMPORT_LIBRARY_TYPE_FUNCS_TEXT(T) "TYPE_FUNCS(" #T ")\n"
static const char kLibraryTypeFuncs[] =
    SLANG_DLL_IMPORT_TYPES(SLANG_DLL_IMPORT_LIBRARY_TYPE_FUNCS_TEXT);

// ## The program, which the LLVM back end builds
//
// The text in front of `kProgramFuncs` defines `LIBRARY`, the path of the library without the
// prefix and the extension that the platform gives to the file, and `C_LIBRARY`, the name of
// the C library of the host.

static const char kProgramFuncs[] = R"(
#define TYPE_FUNCS(T, MAKE_NAME, SUM_NAME) \
    [DllImport(LIBRARY, MAKE_NAME)] T libraryMake_##T(int seed); \
    [DllImport(LIBRARY, SUM_NAME)] double librarySum_##T(T value); \
    int check_##T(int seed) \
    { \
        let expected = checksum_##T(make_##T(seed)); \
        if (checksum_##T(libraryMake_##T(seed)) != expected) \
            return 1; \
        if (librarySum_##T(make_##T(seed)) != expected) \
            return 2; \
        return 0; \
    }

[DllImport(LIBRARY, "librarySum_float2")]
double librarySum_float2(float2 value);

[DllImport(LIBRARY, "librarySumManyValues")]
double librarySumManyValues(
    Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
    IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n);

[DllImport(LIBRARY, "libraryFill")]
void libraryFill(int seed, out Small small, inout float3 vector, out Nested nested, inout Big big);

[DllImport(LIBRARY, "librarySumNarrow")]
int librarySumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e);

[DllImport(LIBRARY, "libraryNarrow8")]
int8_t libraryNarrow8(int value);

[DllImport(LIBRARY, "libraryNarrow16")]
uint16_t libraryNarrow16(int value);

[DllImport(LIBRARY, "libraryIsOdd")]
bool libraryIsOdd(int value);

[DllImport(LIBRARY, "libraryTextLength")]
int libraryTextLength(String text);

// The same function, declared with the type of the pointer to bytes that it receives.
[DllImport(LIBRARY, "libraryTextLength")]
int libraryNativeTextLength(NativeString text);

[DllImport(LIBRARY, "librarySumList")]
int librarySumList(ListNode* head);

// An import that the compiler inlines into its callers, so that the call through the address
// of the native function is in the caller.
[ForceInline]
[DllImport(LIBRARY, "librarySum_Double2")]
double librarySumInlined(Double2 value);

// The functions of the C library of the host. `div` returns a struct in one register, and
// `lldiv` a struct of 16 bytes.
struct DivResult { int quot; int rem; }
struct LongDivResult { int64_t quot; int64_t rem; }

[DllImport(C_LIBRARY, "atoi")]
int parseInt(String text);

[DllImport(C_LIBRARY, "div")]
DivResult divide(int numerator, int denominator);

[DllImport(C_LIBRARY, "lldiv")]
LongDivResult divideLong(int64_t numerator, int64_t denominator);

[DllImport(C_LIBRARY, "malloc")]
ListNode* allocateNode(size_t size);

[DllImport(C_LIBRARY, "free")]
void freeNode(ListNode* node);

// The initializer of a global variable calls an import at the scope of the module.
static double gSumAtModuleScope = librarySum_Long3(make_Long3(7));

// An import that the compiler inlines, with a signature that no other import has, and that
// only the initializer of a global variable calls. Every call through an address of the type
// of this native function is then in the code of the variable, and none is in a function.
struct IntPairAtModuleScope { int a; int b; }

[ForceInline]
[DllImport(LIBRARY, "librarySum_IntPair")]
double librarySumAtModuleScope(IntPairAtModuleScope value);

static double gInlinedSumAtModuleScope = librarySumAtModuleScope(IntPairAtModuleScope(21, -4));

// Returns a new string, so that the argument of an import is a string that the program made.
[noinline]
String makeText(int seed)
{
    if (seed == 1)
        return "one";
    return "another";
}

// Calls the imports that are not about one type, and returns the number of the first check
// that failed, or 0.
int checkOther(int seed)
{
    if (librarySum_float2(make_float2(seed)) != checksum_float2(make_float2(seed)))
        return 1;

    let manyValues = librarySumManyValues(
        make_Small(seed), make_Double2(seed + 1), seed + 2, make_LongDouble(seed + 3),
        make_float2(seed + 4), make_Long3(seed + 5), make_float4(seed + 6), double(seed) * 0.5,
        make_IntPair(seed + 7), make_float3(seed + 8), make_Big(seed + 9), int64_t(seed) - 40,
        make_Bytes3(seed + 10), make_Nested(seed + 11));
    if (manyValues != checksum_manyValues(
            make_Small(seed), make_Double2(seed + 1), seed + 2, make_LongDouble(seed + 3),
            make_float2(seed + 4), make_Long3(seed + 5), make_float4(seed + 6), double(seed) * 0.5,
            make_IntPair(seed + 7), make_float3(seed + 8), make_Big(seed + 9), int64_t(seed) - 40,
            make_Bytes3(seed + 10), make_Nested(seed + 11)))
        return 2;

    Small small;
    float3 vector = make_float3(seed);
    Nested nested;
    Big big = make_Big(seed);
    libraryFill(seed, small, vector, nested, big);
    if (checksum_Small(small) != checksum_Small(make_Small(seed)))
        return 3;
    if (vector.x != make_float3(seed).x || vector.y != make_float3(seed).y + float(seed) ||
        vector.z != make_float3(seed).z)
        return 4;
    if (checksum_Nested(nested) != checksum_Nested(make_Nested(seed + 1)))
        return 5;
    if (big.v[3] != make_Big(seed).v[3] + 1.0f || big.v[7] != make_Big(seed).v[7])
        return 6;

    // The narrow values come from wider ones whose upper bits are set, so the call passes the
    // right value only when it extends each of them as the convention requires.
    let wide = seed * 0x01010101 + 0x12a5c300;
    if (librarySumNarrow(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0) !=
        checksum_narrowValues(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0))
        return 7;
    if (libraryNarrow8(wide >> 8) != int8_t(wide >> 8))
        return 8;
    if (libraryNarrow16(wide >> 4) != uint16_t(wide >> 4))
        return 9;
    if (libraryIsOdd(seed) != ((seed & 1) != 0))
        return 10;

    // A string literal, a string that the program made, and a pointer to bytes.
    if (libraryTextLength("literal") != 7)
        return 11;
    if (libraryTextLength(makeText(seed)) != (seed == 1 ? 3 : 7))
        return 12;
    if (libraryNativeTextLength("native") != 6)
        return 13;

    if (librarySumInlined(make_Double2(seed)) != checksum_Double2(make_Double2(seed)))
        return 14;
    if (gSumAtModuleScope != checksum_Long3(make_Long3(7)))
        return 15;
    IntPair pairAtModuleScope = { 21, -4 };
    if (gInlinedSumAtModuleScope != checksum_IntPair(pairAtModuleScope))
        return 16;

    // The C library reads the bytes of a string, returns a struct in a register and a struct
    // of 16 bytes, and allocates the nodes of a list that the library reads.
    if (parseInt("1234") != 1234)
        return 17;
    let quotient = divide(47 + seed, 7);
    if (quotient.quot != (47 + seed) / 7 || quotient.rem != (47 + seed) % 7)
        return 18;
    let wideNumerator = int64_t(seed) * int64_t(65536) * int64_t(65536) + 5;
    let longQuotient = divideLong(wideNumerator, 3);
    if (longQuotient.quot != wideNumerator / 3 || longQuotient.rem != wideNumerator % 3)
        return 19;

    ListNode* second = allocateNode(size_t(sizeof(ListNode)));
    second.value = seed + 5;
    second.next = nullptr;
    ListNode* first = allocateNode(size_t(sizeof(ListNode)));
    first.value = 3;
    first.next = second;
    let listSum = librarySumList(first);
    freeNode(first);
    freeNode(second);
    if (listSum != seed + 8)
        return 20;
    return 0;
}

// Prints the check that failed, if one did, and returns the number of failures.
int report(NativeString name, int seed, int failedCheck)
{
    if (failedCheck == 0)
        return 0;
    printf("%s: check %d failed for seed %d\n", name, failedCheck, seed);
    return 1;
}
)";

#define SLANG_DLL_IMPORT_PROGRAM_TYPE_FUNCS_TEXT(T) \
    "TYPE_FUNCS(" #T ", \"libraryMake_" #T "\", \"librarySum_" #T "\")\n"
static const char kProgramTypeFuncs[] =
    SLANG_DLL_IMPORT_TYPES(SLANG_DLL_IMPORT_PROGRAM_TYPE_FUNCS_TEXT);

#define SLANG_DLL_IMPORT_PROGRAM_CHECK_TEXT(T) \
    "        failures += report(\"" #T "\", seed, check_" #T "(seed));\n"
static const char kProgramMain[] =
    "export __extern_cpp int main()\n"
    "{\n"
    "    int failures = 0;\n"
    "    for (int seed = 1; seed <= 3; seed++)\n"
    "    {\n" SLANG_DLL_IMPORT_TYPES(
        SLANG_DLL_IMPORT_PROGRAM_CHECK_TEXT) "        failures += report(\"other\", seed, "
                                             "checkOther(seed));\n"
                                             "    }\n"
                                             "    printf(\"%d checks failed\\n\", failures);\n"
                                             "    return failures;\n"
                                             "}\n";

// What the program prints when every import passed its values.
static const char kExpectedOutput[] = "0 checks failed\n";

// The name by which `_slang_rt_load_dll` finds the C library of the host.
#if SLANG_WINDOWS_FAMILY
static const char kCLibraryName[] = "ucrtbase";
#elif SLANG_APPLE_FAMILY
static const char kCLibraryName[] = "System";
#else
static const char kCLibraryName[] = "libc.so.6";
#endif

// Removes the files of the test when the test ends.
struct TemporaryFiles
{
    List<String> paths;

    ~TemporaryFiles()
    {
        for (const auto& path : paths)
            File::remove(path);
    }
};

// Runs `slangc` with `args`, and returns whether it succeeded. The test fails with the output
// of the compiler when it did not.
static bool runSlangc(UnitTestContext* context, const List<String>& args)
{
    CommandLine commandLine;
    commandLine.setExecutableLocation(ExecutableLocation(context->executableDirectory, "slangc"));
    for (const auto& arg : args)
        commandLine.addArg(arg);

    ExecuteResult result;
    if (SLANG_SUCCEEDED(ProcessUtil::execute(commandLine, result)) && result.resultCode == 0)
        return true;

    StringBuilder text;
    text << "slangc failed with code " << result.resultCode << ":\n"
         << result.standardOutput << result.standardError;
    getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
    return false;
}

// Runs the program at `path` and writes what happened to `outResult`. On Linux, the sanitizer
// build asks with `SLANG_TEST_EXECUTABLE_LD_PRELOAD` for the library that a program built by
// `slangc` has to load first, as `slang-test` documents for its `EXECUTABLE` tests.
static SlangResult runProgram(const String& path, ExecuteResult& outResult)
{
    CommandLine commandLine;
#if SLANG_LINUX_FAMILY
    StringBuilder preloadValue;
    if (SLANG_SUCCEEDED(PlatformUtil::getEnvironmentVariable(
            UnownedStringSlice("SLANG_TEST_EXECUTABLE_LD_PRELOAD"),
            preloadValue)) &&
        preloadValue.getLength())
    {
        commandLine.setExecutableLocation(ExecutableLocation("env"));
        StringBuilder preloadAssignment;
        preloadAssignment << "LD_PRELOAD=" << preloadValue;
        commandLine.addArg(preloadAssignment.produceString());
        commandLine.addArg(path);
        return ProcessUtil::execute(commandLine, outResult);
    }
#endif
    ExecutableLocation location;
    location.setPath(path);
    commandLine.setExecutableLocation(location);
    return ProcessUtil::execute(commandLine, outResult);
}

} // namespace LLVMDllImportTest

SLANG_UNIT_TEST(llvmDllImport, NoRenderApi)
{
    using namespace LLVMDllImportTest;

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        // The C++ compiler of the host builds the library and links the program.
        SLANG_IGNORE_TEST;
    }

    // The files are beside `slang-test`, where the program finds `slang-rt` as the programs of
    // the `EXECUTABLE` tests do. The names have the id of the process, so that two runs of the
    // test at the same time do not write the same files.
    String directory;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(Path::getCanonical(unitTestContext->executableDirectory, directory)));
    StringBuilder stemBuilder;
    stemBuilder << "llvm-dll-import-" << Process::getId();
    const String stem = Path::combine(directory, stemBuilder.produceString());

    // `_slang_rt_load_dll` turns the path in the import into the path of the file, with the
    // prefix and the extension that the platform gives to a library.
    const String libraryImportPath = stem + "-library";
    const String libraryPath = SharedLibrary::calcPlatformPath(libraryImportPath.getUnownedSlice());
    const String librarySourcePath = stem + "-library.slang";
    const String programSourcePath = stem + "-program.slang";

    TemporaryFiles temporaryFiles;
    temporaryFiles.paths.add(librarySourcePath);
    temporaryFiles.paths.add(libraryPath);
    temporaryFiles.paths.add(programSourcePath);

    StringBuilder librarySource;
    librarySource << kSharedSource << kLibraryFuncs << kLibraryTypeFuncs;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(librarySourcePath, librarySource)));

    StringBuilder programSource;
    programSource << "#define LIBRARY ";
    StringEscapeUtil::appendQuoted(
        StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp),
        libraryImportPath.getUnownedSlice(),
        programSource);
    programSource << "\n#define C_LIBRARY \"" << kCLibraryName << "\"\n";
    programSource << kSharedSource << kProgramFuncs << kProgramTypeFuncs << kProgramMain;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(programSourcePath, programSource)));

    {
        List<String> args;
        args.add(librarySourcePath);
        args.add("-target");
        args.add("sharedlib");
        args.add("-o");
        args.add(libraryPath);
        SLANG_CHECK_ABORT(runSlangc(unitTestContext, args));
    }

    // Without optimization, each import keeps its own function, which loads the address and
    // calls the native function. With optimization, LLVM inlines that function into the code
    // that calls the import.
    static const char* const kOptimizationLevels[] = {"-O0", "-O2"};
    for (const char* optimizationLevel : kOptimizationLevels)
    {
        StringBuilder programPathBuilder;
        programPathBuilder << stem << "-program" << optimizationLevel
                           << Process::getExecutableSuffix();
        const String programPath = programPathBuilder.produceString();
        temporaryFiles.paths.add(programPath);

        List<String> args;
        args.add(programSourcePath);
        args.add("-target");
        args.add("exe");
        args.add("-emit-cpu-via-llvm");
        args.add(optimizationLevel);
        args.add("-o");
        args.add(programPath);
        SLANG_CHECK_ABORT(runSlangc(unitTestContext, args));

        ExecuteResult result;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(runProgram(programPath, result)));
        // The program ends its lines as the platform does.
        const bool passed = result.resultCode == 0 && StringUtil::areLinesEqual(
                                                          result.standardOutput.getUnownedSlice(),
                                                          UnownedStringSlice(kExpectedOutput));
        if (!passed)
        {
            StringBuilder text;
            text << "the program built with " << optimizationLevel << " returned "
                 << result.resultCode << " and printed:\n"
                 << result.standardOutput << result.standardError;
            getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
        }
        SLANG_CHECK(passed);
    }
}
