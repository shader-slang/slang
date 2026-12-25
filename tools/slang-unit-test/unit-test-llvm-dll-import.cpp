// unit-test-llvm-dll-import.cpp

#include "unit-test-llvm-dll-import.h"

#include "core/slang-io.h"
#include "core/slang-platform.h"
#include "core/slang-process-util.h"
#include "core/slang-process.h"
#include "core/slang-string-escape-util.h"
#include "core/slang-string-util.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// A program calls a `[DllImport]` function through the address that `slang-rt` finds in a
// library, where the function is a `[DllExport]` function, and both sides pass each value as
// the C calling convention of the host says. These tests build a library and a program that
// imports the functions of the library. The C++ back end builds one of the two, whose
// functions the C++ compiler of the host compiles, and the LLVM back end builds the other one.
// The library also imports a function that the program exports, and the program imports
// functions of the C library of the host. A value survives a call only when both sides agree
// on the registers and on the memory that hold it.
//
// The library and the program are Slang code, so they share the text of the types, of the
// functions that make a value of each type from a seed, and of the functions that reduce a
// value to a checksum. The program compares the checksum of what an import returned or
// received with the checksum of the value that it makes from the same seed.
//
// An import is also called by the two other kinds of code that the LLVM back end produces. The
// program loads a shared library that the LLVM back end builds from the same imports and the
// same checks, and `llvmDllImportHostCallable` runs imports of the C library in JIT compiled
// code.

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

// The checksum of the bytes of a string.
int checksum_text(String text)
{
    let bytes = Ptr<uint8_t>(NativeString(text).getBuffer());
    int sum = 0;
    for (int i = 0; i < text.length; i++)
        sum += int(bytes[i]) * (i + 1);
    return sum;
}
)";

// The structs that the library takes and returns by value.
#define SLANG_DLL_IMPORT_STRUCT_TYPES(X) \
    X(Small)                             \
    X(IntPair)                           \
    X(Bytes3)                            \
    X(Flags)                             \
    X(FloatIntFloat)                     \
    X(Double2)                           \
    X(Long2)                             \
    X(LongDouble)                        \
    X(Long3)                             \
    X(Big)                               \
    X(Nested)

// The vectors and the matrix that the library takes by value.
#define SLANG_DLL_IMPORT_VECTOR_TYPES(X) \
    X(float2)                            \
    X(float3)                            \
    X(float4)                            \
    X(int3)                              \
    X(double3)                           \
    X(float2x2)

#define SLANG_DLL_IMPORT_TAKEN_TYPES(X) \
    SLANG_DLL_IMPORT_STRUCT_TYPES(X)    \
    SLANG_DLL_IMPORT_VECTOR_TYPES(X)

// The library returns a vector or a matrix by value only on the platforms where the C++
// compiler returns the class that the C++ prelude declares for it as it returns the C struct
// of the elements, which is what the LLVM back end expects. The Microsoft C++ compiler
// returns a class that has a constructor through a hidden pointer, unlike a struct of 1, 2,
// 4 or 8 bytes on x64 and unlike a struct of any size on ARM64.
#if SLANG_WINDOWS_FAMILY
#define SLANG_DLL_IMPORT_RETURNED_TYPES(X) SLANG_DLL_IMPORT_STRUCT_TYPES(X)
#else
#define SLANG_DLL_IMPORT_RETURNED_TYPES(X) SLANG_DLL_IMPORT_TAKEN_TYPES(X)
#endif

// ## The library

static const char kLibraryFuncs[] = R"(
#define SUM_FUNC(T) \
    [DllExport] export double librarySum_##T(T value) { return checksum_##T(value); }
#define MAKE_FUNC(T) \
    [DllExport] export T libraryMake_##T(int seed) { return make_##T(seed); }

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
export void libraryScale(__ref Double2 value, double factor)
{
    value.x = value.x * factor;
    value.y = value.y * factor;
}

[DllExport]
export int librarySumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e)
{
    return checksum_narrowValues(a, b, c, d, e);
}

// The library takes an array by value as the struct of its elements.
[DllExport]
export double librarySumArray(float values[4], int scale)
{
    return double(values[0] + values[1] * 2.0f + values[2] * 3.0f + values[3] * 4.0f) *
           double(scale);
}

[DllExport] export int8_t libraryNarrow8(int value) { return int8_t(value); }
[DllExport] export uint16_t libraryNarrow16(int value) { return uint16_t(value); }
[DllExport] export bool libraryIsOdd(int value) { return (value & 1) != 0; }

// The library receives a `String` parameter as a pointer to bytes, and makes a string with a
// copy of the bytes.
[DllExport] export int libraryTextLength(String text) { return text.length; }
[DllExport] export int libraryTextChecksum(String text) { return checksum_text(text); }

// Changes a byte that the caller passed after the library has made `text` from the bytes, and
// returns that byte of `text`, which keeps what it copied.
[DllExport]
export int libraryFirstByteOfCopy(String text, uint8_t* bytes)
{
    bytes[0] = uint8_t(88);
    return int(Ptr<uint8_t>(NativeString(text).getBuffer())[0]);
}

// Returns the pointer to bytes that it received.
[DllExport] export NativeString libraryEchoText(NativeString text) { return text; }

[DllExport]
export int librarySumList(ListNode* head)
{
    int sum = 0;
    for (ListNode* node = head; node != nullptr; node = node->next)
        sum += node->value;
    return sum;
}

// A function that the program exports. The empty path names the program that loaded the
// library.
[DllImport("", "programSum")]
double programSum(String text, FloatIntFloat value, int seed);

[DllExport]
export double libraryCallProgram(int seed)
{
    return programSum("from the library", make_FloatIntFloat(seed), seed);
}
)";

#define SLANG_DLL_IMPORT_LIBRARY_SUM_FUNC_TEXT(T) "SUM_FUNC(" #T ")\n"
#define SLANG_DLL_IMPORT_LIBRARY_MAKE_FUNC_TEXT(T) "MAKE_FUNC(" #T ")\n"
static const char kLibraryTypeFuncs[] =
    SLANG_DLL_IMPORT_TAKEN_TYPES(SLANG_DLL_IMPORT_LIBRARY_SUM_FUNC_TEXT)
        SLANG_DLL_IMPORT_RETURNED_TYPES(SLANG_DLL_IMPORT_LIBRARY_MAKE_FUNC_TEXT);

// ## The code that calls the imports
//
// The program and the shared library that it loads call the same imports and make the same
// checks, so they share the text of this section. The text in front of it defines `LIBRARY`,
// the path of the library without the prefix and the extension that the platform gives to the
// file, `C_LIBRARY`, the name of the C library of the host, and `IMAGE`, the name of the image
// in the line that a failed check prints.

// The imports of the C library of the host, which the JIT compiled code calls as well.
static const char kCLibraryFuncs[] = R"(
// `div` returns a struct in one register, and `lldiv` a struct of 16 bytes.
struct DivResult { int quot; int rem; }
struct LongDivResult { int64_t quot; int64_t rem; }

[DllImport(C_LIBRARY, "atoi")]
int parseInt(String text);

[DllImport(C_LIBRARY, "div")]
DivResult divide(int numerator, int denominator);

[DllImport(C_LIBRARY, "lldiv")]
LongDivResult divideLong(int64_t numerator, int64_t denominator);

// The initializer of a global variable calls an import while the code is loaded.
static int gParsedAtModuleScope = parseInt("77");

// Calls the imports above, and returns the number of the first check that failed, or 0. The
// C library reads the bytes of a string, and returns a struct in a register and a struct of
// 16 bytes.
int checkCLibrary(int seed)
{
    if (parseInt("1234") != 1234)
        return 1;
    let quotient = divide(47 + seed, 7);
    if (quotient.quot != (47 + seed) / 7 || quotient.rem != (47 + seed) % 7)
        return 2;
    let wideNumerator = int64_t(seed) * int64_t(65536) * int64_t(65536) + 5;
    let longQuotient = divideLong(wideNumerator, 3);
    if (longQuotient.quot != wideNumerator / 3 || longQuotient.rem != wideNumerator % 3)
        return 3;
    if (gParsedAtModuleScope != 77)
        return 4;
    return 0;
}
)";

static const char kProgramFuncs[] = R"(
// An import that takes a `T`, and the check that the library received the value.
#define SUM_FUNCS(T, NAME) \
    [DllImport(LIBRARY, NAME)] double librarySum_##T(T value); \
    int checkSum_##T(int seed) \
    { \
        return librarySum_##T(make_##T(seed)) == checksum_##T(make_##T(seed)) ? 0 : 1; \
    }

// An import that returns a `T`, and the check that the program received the value.
#define MAKE_FUNCS(T, NAME) \
    [DllImport(LIBRARY, NAME)] T libraryMake_##T(int seed); \
    int checkMake_##T(int seed) \
    { \
        return checksum_##T(libraryMake_##T(seed)) == checksum_##T(make_##T(seed)) ? 0 : 1; \
    }

[DllImport(LIBRARY, "librarySumManyValues")]
double librarySumManyValues(
    Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
    IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n);

[DllImport(LIBRARY, "libraryFill")]
void libraryFill(int seed, out Small small, inout float3 vector, out Nested nested, inout Big big);

[DllImport(LIBRARY, "libraryScale")]
void libraryScale(__ref Double2 value, double factor);

[DllImport(LIBRARY, "librarySumNarrow")]
int librarySumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e);

[DllImport(LIBRARY, "librarySumArray")]
double librarySumArray(float values[4], int scale);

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

[DllImport(LIBRARY, "libraryTextChecksum")]
int libraryTextChecksum(String text);

// The library declares the first parameter as a `String`, which it receives as a pointer to
// bytes. The program declares the pointer, so that it can pass bytes that it changes later.
[DllImport(LIBRARY, "libraryFirstByteOfCopy")]
int libraryFirstByteOfCopy(uint8_t* text, uint8_t* bytes);

[DllImport(LIBRARY, "libraryEchoText")]
NativeString libraryEchoText(NativeString text);

[DllImport(LIBRARY, "librarySumList")]
int librarySumList(ListNode* head);

[DllImport(LIBRARY, "libraryCallProgram")]
double libraryCallProgram(int seed);

// What `programSum` returns, the function that the library imports from the program.
double checksum_programSum(String text, FloatIntFloat value, int seed)
{
    return double(checksum_text(text)) + checksum_FloatIntFloat(value) * 3.0 + double(seed) * 5.0;
}

// An import that the compiler inlines into its callers, so that the call through the address
// of the native function is in the caller.
[ForceInline]
[DllImport(LIBRARY, "librarySum_Double2")]
double librarySumInlined(Double2 value);

// The functions of the C library of the host that allocate the nodes of a list and the bytes
// of a string.
[DllImport(C_LIBRARY, "malloc")]
ListNode* allocateNode(size_t size);

[DllImport(C_LIBRARY, "free")]
void freeNode(ListNode* node);

[DllImport(C_LIBRARY, "malloc")]
uint8_t* allocateBytes(size_t size);

[DllImport(C_LIBRARY, "free")]
void freeBytes(uint8_t* bytes);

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
        return 1;

    Small small;
    float3 vector = make_float3(seed);
    Nested nested;
    Big big = make_Big(seed);
    libraryFill(seed, small, vector, nested, big);
    if (checksum_Small(small) != checksum_Small(make_Small(seed)))
        return 2;
    if (vector.x != make_float3(seed).x || vector.y != make_float3(seed).y + float(seed) ||
        vector.z != make_float3(seed).z)
        return 3;
    if (checksum_Nested(nested) != checksum_Nested(make_Nested(seed + 1)))
        return 4;
    if (big.v[3] != make_Big(seed).v[3] + 1.0f || big.v[7] != make_Big(seed).v[7])
        return 5;

    // The narrow values come from wider ones whose upper bits are set, so the call passes the
    // right value only when it extends each of them as the convention requires.
    let wide = seed * 0x01010101 + 0x12a5c300;
    if (librarySumNarrow(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0) !=
        checksum_narrowValues(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0))
        return 6;
    if (libraryNarrow8(wide >> 8) != int8_t(wide >> 8))
        return 7;
    if (libraryNarrow16(wide >> 4) != uint16_t(wide >> 4))
        return 8;
    if (libraryIsOdd(seed) != ((seed & 1) != 0))
        return 9;

    // A string literal, a string that the program made, and a pointer to bytes.
    if (libraryTextLength("literal") != 7)
        return 10;
    if (libraryTextLength(makeText(seed)) != (seed == 1 ? 3 : 7))
        return 11;
    if (libraryNativeTextLength("native") != 6)
        return 12;

    if (librarySumInlined(make_Double2(seed)) != checksum_Double2(make_Double2(seed)))
        return 13;
    if (gSumAtModuleScope != checksum_Long3(make_Long3(7)))
        return 14;
    IntPair pairAtModuleScope = { 21, -4 };
    if (gInlinedSumAtModuleScope != checksum_IntPair(pairAtModuleScope))
        return 15;

    // A `ref` parameter is the address of the variable of the caller, which the library
    // writes to.
    Double2 scaled = make_Double2(seed);
    libraryScale(scaled, 3.0);
    if (scaled.x != make_Double2(seed).x * 3.0 || scaled.y != make_Double2(seed).y * 3.0)
        return 16;

    // The C library allocates the nodes of a list that the library reads.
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
        return 17;

    // The library reads the bytes of a string that it made from the bytes that it received,
    // and the string does not change when those bytes do.
    if (libraryTextChecksum("checksum") != checksum_text("checksum"))
        return 18;
    let text = makeText(seed);
    if (libraryTextChecksum(text) != checksum_text(text))
        return 19;
    uint8_t* bytes = allocateBytes(size_t(3));
    bytes[0] = uint8_t(97);
    bytes[1] = uint8_t(98 + seed);
    bytes[2] = uint8_t(0);
    let firstByteOfCopy = libraryFirstByteOfCopy(bytes, bytes);
    let firstByte = int(bytes[0]);
    freeBytes(bytes);
    if (firstByteOfCopy != 97 || firstByte != 88)
        return 20;
    if (checksum_text(String(libraryEchoText(text))) != checksum_text(text))
        return 21;

    // The library calls the function that the program exports.
    if (libraryCallProgram(seed) !=
        checksum_programSum("from the library", make_FloatIntFloat(seed), seed))
        return 22;

    float values[4] = { float(seed), 0.5f, float(seed) * 2.0f, -1.0f };
    if (librarySumArray(values, seed + 1) !=
        double(values[0] + values[1] * 2.0f + values[2] * 3.0f + values[3] * 4.0f) * double(seed + 1))
        return 23;

    // The checks of the other imports of the C library have the numbers from 24 on.
    let cLibraryCheck = checkCLibrary(seed);
    if (cLibraryCheck != 0)
        return 23 + cLibraryCheck;
    return 0;
}

// Prints the check that failed, if one did, and returns the number of failures.
int report(NativeString name, int seed, int failedCheck)
{
    if (failedCheck == 0)
        return 0;
    printf("%s: %s: check %d failed for seed %d\n", IMAGE, name, failedCheck, seed);
    return 1;
}
)";

#define SLANG_DLL_IMPORT_PROGRAM_SUM_FUNCS_TEXT(T) "SUM_FUNCS(" #T ", \"librarySum_" #T "\")\n"
#define SLANG_DLL_IMPORT_PROGRAM_MAKE_FUNCS_TEXT(T) "MAKE_FUNCS(" #T ", \"libraryMake_" #T "\")\n"
static const char kProgramTypeFuncs[] =
    SLANG_DLL_IMPORT_TAKEN_TYPES(SLANG_DLL_IMPORT_PROGRAM_SUM_FUNCS_TEXT)
        SLANG_DLL_IMPORT_RETURNED_TYPES(SLANG_DLL_IMPORT_PROGRAM_MAKE_FUNCS_TEXT);

#define SLANG_DLL_IMPORT_PROGRAM_SUM_CHECK_TEXT(T) \
    "    failures += report(\"librarySum_" #T "\", seed, checkSum_" #T "(seed));\n"
#define SLANG_DLL_IMPORT_PROGRAM_MAKE_CHECK_TEXT(T) \
    "    failures += report(\"libraryMake_" #T "\", seed, checkMake_" #T "(seed));\n"
static const char kCheckAllStart[] = R"(
// Calls every import for `seed`, and returns the number of the checks that failed.
int checkAll(int seed)
{
    int failures = 0;
)";
static const char kProgramTypeChecks[] =
    SLANG_DLL_IMPORT_TAKEN_TYPES(SLANG_DLL_IMPORT_PROGRAM_SUM_CHECK_TEXT)
        SLANG_DLL_IMPORT_RETURNED_TYPES(SLANG_DLL_IMPORT_PROGRAM_MAKE_CHECK_TEXT);
static const char kCheckAllEnd[] = R"(    failures += report("other", seed, checkOther(seed));
    return failures;
}
)";

// The program exports the function that the library imports. It calls the imports itself, and
// then asks the shared library to call them. The text in front of `kProgramMain` defines
// `CONSUMER_LIBRARY`, the path of the shared library. The loop ends after the first seed for
// which a check failed, and the shared library runs only for a seed that the program passed,
// so that the program prints at most one line for each check, which is less than a pipe holds.
static const char kProgramMain[] = R"(
[DllExport]
export double programSum(String text, FloatIntFloat value, int seed)
{
    return checksum_programSum(text, value, seed);
}

[DllImport(CONSUMER_LIBRARY, "consumerCheckAll")]
int consumerCheckAll(int seed);

export __extern_cpp int main()
{
    int failures = 0;
    for (int seed = 1; seed <= 3 && failures == 0; seed++)
    {
        failures += checkAll(seed);
        if (failures == 0)
            failures += consumerCheckAll(seed);
    }
    printf("%d checks failed\n", failures);
    return failures;
}
)";

// The shared library exports the function that the program calls once for each seed, so the
// function is `[DllExport]`: a shared library exports no other function. The first call loads
// the address of each native function, and the later calls go through the addresses that the
// first one stored.
static const char kConsumerLibraryFuncs[] = R"(
[DllExport]
int consumerCheckAll(int seed)
{
    return checkAll(seed);
}
)";

// What the program prints when every import passed its values.
static const char kExpectedOutput[] = "0 checks failed\n";

// The function that the test calls in JIT compiled code. It returns the number of the first
// check that failed, or 0, and -1 when another back end than LLVM emitted the code.
static const char kHostCallableFuncs[] = R"(
export __extern_cpp int checkCLibraryImports(int seed)
{
    __target_switch
    {
    case llvm:
        return checkCLibrary(seed);
    case cpp:
        return -1;
    }
}
)";

// The name by which `_slang_rt_load_dll` finds the C library of the host.
#if SLANG_WINDOWS_FAMILY
static const char kCLibraryName[] = "ucrtbase";
#elif SLANG_APPLE_FAMILY
static const char kCLibraryName[] = "System";
#else
static const char kCLibraryName[] = "libc.so.6";
#endif

// Appends `path` to `builder` as a string literal of Slang.
static void appendQuotedPath(const String& path, StringBuilder& builder)
{
    StringEscapeUtil::appendQuoted(
        StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp),
        path.getUnownedSlice(),
        builder);
}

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
    StringBuilder text;
    if (SLANG_FAILED(ProcessUtil::execute(commandLine, result)))
    {
        text << "slangc could not be run\n";
    }
    else if (result.resultCode != 0)
    {
        text << "slangc failed with code " << result.resultCode << ":\n"
             << result.standardOutput << result.standardError;
    }
    else
    {
        return true;
    }
    getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
    return false;
}

// The time after which the test ends a program that still runs. On Windows, a program that
// cannot load a library or find a function in it shows a dialog of `slang-rt`, and runs until
// someone closes the dialog.
static const int kProgramTimeOutInSeconds = 120;

// Runs the program at `path`, and writes its exit code and what it printed to `outResult`.
// Returns `SLANG_E_TIME_OUT` after ending a program that ran for `kProgramTimeOutInSeconds`.
static SlangResult runProgram(const String& path, ExecuteResult& outResult)
{
    outResult.init();

    CommandLine commandLine;
    ExecutableLocation location;
    location.setPath(path);
    commandLine.setExecutableLocation(location);
#if SLANG_LINUX_FAMILY
    // The sanitizer build asks with `SLANG_TEST_EXECUTABLE_LD_PRELOAD` for the library that a
    // program built by `slangc` has to load first, as `slang-test` documents for its
    // `EXECUTABLE` tests.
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
    }
#endif

    RefPtr<Process> process;
    SLANG_RETURN_ON_FAIL(Process::create(commandLine, 0, process));

    // The test reads what the program printed after the program has ended. The program prints
    // less than a pipe holds, so it never waits for the test to read.
    SlangResult result = SLANG_OK;
    if (!process->waitForTermination(kProgramTimeOutInSeconds * 1000))
    {
        // The test waits until the program is gone, so that it can remove the files that the
        // program has open.
        process->terminate(-1);
        if (!process->waitForTermination(5 * 1000))
            process->kill(-1);
        result = SLANG_E_TIME_OUT;
    }
    SLANG_RETURN_ON_FAIL(ProcessUtil::readUntilTermination(process, outResult));
    return result;
}

// Runs `slangc` to build the image at `outputPath` from the Slang code at `sourcePath`, and
// returns whether it succeeded. `target` is `exe` or `sharedlib`. The LLVM back end builds the
// image at `llvmOptimizationLevel`, and the C++ back end builds it when that level is null.
static bool buildImage(
    UnitTestContext* context,
    const String& sourcePath,
    const char* target,
    const char* llvmOptimizationLevel,
    const String& outputPath)
{
    List<String> args;
    args.add(sourcePath);
    args.add("-target");
    args.add(target);
    if (llvmOptimizationLevel)
    {
        args.add("-emit-cpu-via-llvm");
        args.add(llvmOptimizationLevel);
    }
    args.add("-o");
    args.add(outputPath);
    return runSlangc(context, args);
}

void testProgramAndLibrary(
    UnitTestContext* unitTestContext,
    const char* name,
    ImageFromLLVM imageFromLLVM,
    const String& librarySource,
    const String& programSource,
    const String& consumerSource,
    const char* expectedOutput)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        // The C++ compiler of the host builds one image and links the other one.
        SLANG_IGNORE_TEST;
    }

    // The files are beside `slang-test`, where the program finds `slang-rt` as the programs of
    // the `EXECUTABLE` tests do. The names have the id of the process, so that two runs of the
    // test at the same time do not write the same files.
    String directory;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(Path::getCanonical(unitTestContext->executableDirectory, directory)));
    StringBuilder stemBuilder;
    stemBuilder << name << "-" << Process::getId();
    const String stem = Path::combine(directory, stemBuilder.produceString());

    // `_slang_rt_load_dll` turns the path in the import into the path of the file, with the
    // prefix and the extension that the platform gives to a library.
    const String libraryImportPath = stem + "-library";
    const String libraryPath = SharedLibrary::calcPlatformPath(libraryImportPath.getUnownedSlice());
    const String librarySourcePath = stem + "-library.slang";
    const String programSourcePath = stem + "-program.slang";
    const String programPath = stem + "-program" + Process::getExecutableSuffix();

    // The shared library that the program loads, in a test that has a source for it. The LLVM
    // back end builds it whatever builds the program, so that the code of that library is code
    // of the LLVM back end in each test.
    const bool hasConsumer = consumerSource.getLength() != 0;
    const String consumerImportPath = stem + "-consumer";
    const String consumerPath =
        SharedLibrary::calcPlatformPath(consumerImportPath.getUnownedSlice());
    const String consumerSourcePath = stem + "-consumer.slang";

    TemporaryFiles temporaryFiles;
    temporaryFiles.paths.add(librarySourcePath);
    temporaryFiles.paths.add(libraryPath);
    temporaryFiles.paths.add(programSourcePath);
    temporaryFiles.paths.add(programPath);
    temporaryFiles.paths.add(consumerSourcePath);
    temporaryFiles.paths.add(consumerPath);

    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(librarySourcePath, librarySource)));

    // The definitions that the source of the program and the source of the shared library
    // follow.
    StringBuilder definitions;
    definitions << "#define LIBRARY ";
    appendQuotedPath(libraryImportPath, definitions);
    definitions << "\n#define C_LIBRARY \"" << kCLibraryName << "\"\n#define CONSUMER_LIBRARY ";
    appendQuotedPath(consumerImportPath, definitions);
    definitions << "\n";

    StringBuilder programText;
    programText << definitions << programSource;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(programSourcePath, programText)));

    if (hasConsumer)
    {
        StringBuilder consumerText;
        consumerText << definitions << consumerSource;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(consumerSourcePath, consumerText)));
    }

    // The C++ back end builds its image once.
    if (imageFromLLVM == ImageFromLLVM::Program)
    {
        SLANG_CHECK_ABORT(
            buildImage(unitTestContext, librarySourcePath, "sharedlib", nullptr, libraryPath));
    }
    else
    {
        SLANG_CHECK_ABORT(
            buildImage(unitTestContext, programSourcePath, "exe", nullptr, programPath));
    }

    // Without optimization, each import keeps its own function, which loads the address and
    // calls the native function, and each export keeps the function with the native signature
    // that calls it. With optimization, LLVM inlines these functions into the code that calls
    // the import, and the code of an export into the function with the native signature.
    static const char* const kOptimizationLevels[] = {"-O0", "-O2"};
    for (const char* optimizationLevel : kOptimizationLevels)
    {
        // The images of each level replace the ones of the level before. The program of that
        // level has ended by then, so nothing has the files open.
        if (hasConsumer)
        {
            SLANG_CHECK_ABORT(buildImage(
                unitTestContext,
                consumerSourcePath,
                "sharedlib",
                optimizationLevel,
                consumerPath));
        }
        if (imageFromLLVM == ImageFromLLVM::Program)
        {
            SLANG_CHECK_ABORT(buildImage(
                unitTestContext,
                programSourcePath,
                "exe",
                optimizationLevel,
                programPath));
        }
        else
        {
            SLANG_CHECK_ABORT(buildImage(
                unitTestContext,
                librarySourcePath,
                "sharedlib",
                optimizationLevel,
                libraryPath));
        }

        ExecuteResult result;
        const SlangResult runResult = runProgram(programPath, result);
        // The program ends its lines as the platform does.
        const bool passed = SLANG_SUCCEEDED(runResult) && result.resultCode == 0 &&
                            StringUtil::areLinesEqual(
                                result.standardOutput.getUnownedSlice(),
                                UnownedStringSlice(expectedOutput));
        if (!passed)
        {
            StringBuilder text;
            text << "the program with the "
                 << (imageFromLLVM == ImageFromLLVM::Program ? "program" : "library")
                 << " built with " << optimizationLevel;
            if (runResult == SLANG_E_TIME_OUT)
                text << " did not end in " << kProgramTimeOutInSeconds << " seconds";
            else if (SLANG_FAILED(runResult))
                text << " could not be run";
            else
                text << " returned " << result.resultCode;
            text << " and printed:\n" << result.standardOutput << result.standardError;
            getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
        }
        SLANG_CHECK(passed);
    }
}

// Builds the library, the program and the shared library that the program loads, and checks
// that every call between them passed its values.
static void testImports(
    UnitTestContext* unitTestContext,
    const char* name,
    ImageFromLLVM imageFromLLVM)
{
    StringBuilder librarySource;
    librarySource << kSharedSource << kLibraryFuncs << kLibraryTypeFuncs;

    // The text that the program and the shared library have in common.
    StringBuilder importingSource;
    importingSource << kSharedSource << kCLibraryFuncs << kProgramFuncs << kProgramTypeFuncs
                    << kCheckAllStart << kProgramTypeChecks << kCheckAllEnd;

    StringBuilder programSource;
    programSource << "#define IMAGE \"program\"\n" << importingSource << kProgramMain;

    StringBuilder consumerSource;
    consumerSource << "#define IMAGE \"shared library\"\n"
                   << importingSource << kConsumerLibraryFuncs;

    testProgramAndLibrary(
        unitTestContext,
        name,
        imageFromLLVM,
        librarySource.produceString(),
        programSource.produceString(),
        consumerSource.produceString(),
        kExpectedOutput);
}

} // namespace LLVMDllImportTest

// The LLVM back end builds the program, which calls each import through the address that
// `slang-rt` finds in the library, and which exports the function that the library imports.
SLANG_UNIT_TEST(llvmDllImport, NoRenderApi)
{
    using namespace LLVMDllImportTest;
    testImports(unitTestContext, "llvm-dll-import", ImageFromLLVM::Program);
}

// The LLVM back end builds the library, which exports each `[DllExport]` function with the
// signature that the program expects, and which imports a function of the program.
SLANG_UNIT_TEST(llvmDllExport, NoRenderApi)
{
    using namespace LLVMDllImportTest;
    testImports(unitTestContext, "llvm-dll-export", ImageFromLLVM::Library);
}

// JIT compiled code calls an import as a program does: it takes the two functions of `slang-rt`
// that load a library and find a function from the `slang-rt` that the compiler has loaded.
// The code runs in the process of the test, and `slang-rt` keeps a library that an import has
// loaded until the process ends, so the code imports only functions of the C library of the
// host, which the process has loaded anyway. A library that the test builds, as the tests above
// do, would be a file that the test cannot remove on Windows.
SLANG_UNIT_TEST(llvmDllImportHostCallable, NoRenderApi)
{
    using namespace LLVMDllImportTest;

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_HOST_CALLABLE;

    // The code is compiled without optimization, so that each import keeps its own function,
    // and these functions are in front of `checkCLibraryImports` in the code. The function
    // check of UBSan reads the bytes in front of a function that is called through a pointer,
    // where the JIT does not have to map memory for the first function of the code.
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

    StringBuilder source;
    source << "#define C_LIBRARY \"" << kCLibraryName << "\"\n"
           << kCLibraryFuncs << kHostCallableFuncs;

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmDllImportHostCallable",
        "llvmDllImportHostCallable.slang",
        source.getBuffer(),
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

    // The JIT runs the initializer of the global variable while it loads the code, so the
    // load itself calls an import.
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

    typedef int (*CheckCLibraryImportsFunc)(int);
    auto checkCLibraryImports =
        (CheckCLibraryImportsFunc)sharedLibrary->findFuncByName("checkCLibraryImports");
    SLANG_CHECK_ABORT(checkCLibraryImports != nullptr);

    // The first call loads the address of each native function, and the second call goes
    // through the addresses that the first one stored.
    SLANG_CHECK(checkCLibraryImports(1) == 0);
    SLANG_CHECK(checkCLibraryImports(2) == 0);
}
