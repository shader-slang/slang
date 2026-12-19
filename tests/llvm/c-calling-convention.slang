//TEST:SIMPLE(filecheck=SYSV): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WIN64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple arm64-apple-macosx14.0
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-pc-windows-msvc

// Checks the signatures that the LLVM back end gives to the functions that native code defines
// or calls. Each of them is the signature that Clang gives to the C function with the same
// parameters, where the C type of a Slang struct is the struct with the same fields, the C
// type of a vector is a struct of its elements, and the C type of a matrix is a struct of its
// rows. The lines for one prefix are the rules of one calling convention:
//
// - SYSV, the System V convention of x86-64: an aggregate of at most 16 bytes travels in one
//   or two registers, a general-purpose one for each 8 bytes that hold an integer and a vector
//   one for each 8 bytes that hold only floating-point values; a larger aggregate is copied to
//   the stack (`byval`), and a larger result is written through a hidden pointer (`sret`).
// - WIN64, the Microsoft x64 convention: an aggregate of 1, 2, 4 or 8 bytes travels as an
//   integer of that size; any other aggregate is passed as the address of a copy, and returned
//   through a hidden pointer.
// - AARCH64, the convention of Linux, macOS and Windows on AArch64: an aggregate of one to
//   four floating-point values of one type travels in as many vector registers; another
//   aggregate of at most 16 bytes travels in one or two general-purpose registers; a larger
//   one is passed as the address of a copy, and returned through a hidden pointer.
//
// `tools/slang-unit-test/unit-test-llvm-c-calling-convention.cpp` runs code of both sides
// against each other on the host; this test covers the conventions of the other targets.

struct Float2 { float x, y; }
struct Float3 { float x, y, z; }
struct Double2 { double x, y; }
struct Double3 { double x, y, z; }
struct Int1 { int a; }
struct Int3 { int a, b, c; }
struct Long2 { int64_t a, b; }
struct Long3 { int64_t a, b, c; }
struct FloatInt { float a; int b; }
struct DoubleInt { double a; int b; }
struct LongDouble { int64_t a; double b; }
struct Bytes3 { int8_t a, b, c; }
struct Float5 { float a[5]; }
struct Nested { Float3 dir; float scale; }

#define PROBE(T) \
    __extern_cpp T ret_##T(); \
    __extern_cpp float take_##T(T v); \
    float call_##T() { return take_##T(ret_##T()); }

PROBE(Float2)
// SYSV-DAG: declare double @ret_Float2()
// SYSV-DAG: declare float @take_Float2(double)
// WIN64-DAG: declare i64 @ret_Float2()
// WIN64-DAG: declare float @take_Float2(i64)
// AARCH64-DAG: declare [2 x float] @ret_Float2()
// AARCH64-DAG: declare float @take_Float2([2 x float])
PROBE(Float3)
// SYSV-DAG: declare { double, float } @ret_Float3()
// SYSV-DAG: declare float @take_Float3(double, float)
// WIN64-DAG: declare void @ret_Float3(ptr sret([12 x i8]) align 4)
// WIN64-DAG: declare float @take_Float3(ptr)
// AARCH64-DAG: declare [3 x float] @ret_Float3()
// AARCH64-DAG: declare float @take_Float3([3 x float])
PROBE(Double2)
// SYSV-DAG: declare { double, double } @ret_Double2()
// SYSV-DAG: declare float @take_Double2(double, double)
// WIN64-DAG: declare void @ret_Double2(ptr sret([16 x i8]) align 8)
// WIN64-DAG: declare float @take_Double2(ptr)
// AARCH64-DAG: declare [2 x double] @ret_Double2()
// AARCH64-DAG: declare float @take_Double2([2 x double])
PROBE(Double3)
// SYSV-DAG: declare void @ret_Double3(ptr sret([24 x i8]) align 8)
// SYSV-DAG: declare float @take_Double3(ptr byval([24 x i8]) align 8)
// WIN64-DAG: declare void @ret_Double3(ptr sret([24 x i8]) align 8)
// WIN64-DAG: declare float @take_Double3(ptr)
// AARCH64-DAG: declare [3 x double] @ret_Double3()
// AARCH64-DAG: declare float @take_Double3([3 x double])
PROBE(Int1)
// SYSV-DAG: declare i32 @ret_Int1()
// SYSV-DAG: declare float @take_Int1(i32)
// WIN64-DAG: declare i32 @ret_Int1()
// WIN64-DAG: declare float @take_Int1(i32)
// AARCH64-DAG: declare i64 @ret_Int1()
// AARCH64-DAG: declare float @take_Int1(i64)
PROBE(Int3)
// SYSV-DAG: declare { i64, i32 } @ret_Int3()
// SYSV-DAG: declare float @take_Int3(i64, i32)
// WIN64-DAG: declare void @ret_Int3(ptr sret([12 x i8]) align 4)
// WIN64-DAG: declare float @take_Int3(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_Int3()
// AARCH64-DAG: declare float @take_Int3([2 x i64])
PROBE(Long2)
// SYSV-DAG: declare { i64, i64 } @ret_Long2()
// SYSV-DAG: declare float @take_Long2(i64, i64)
// WIN64-DAG: declare void @ret_Long2(ptr sret([16 x i8]) align 8)
// WIN64-DAG: declare float @take_Long2(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_Long2()
// AARCH64-DAG: declare float @take_Long2([2 x i64])
PROBE(Long3)
// SYSV-DAG: declare void @ret_Long3(ptr sret([24 x i8]) align 8)
// SYSV-DAG: declare float @take_Long3(ptr byval([24 x i8]) align 8)
// WIN64-DAG: declare void @ret_Long3(ptr sret([24 x i8]) align 8)
// WIN64-DAG: declare float @take_Long3(ptr)
// AARCH64-DAG: declare void @ret_Long3(ptr sret([24 x i8]) align 8)
// AARCH64-DAG: declare float @take_Long3(ptr)
PROBE(FloatInt)
// SYSV-DAG: declare i64 @ret_FloatInt()
// SYSV-DAG: declare float @take_FloatInt(i64)
// WIN64-DAG: declare i64 @ret_FloatInt()
// WIN64-DAG: declare float @take_FloatInt(i64)
// AARCH64-DAG: declare i64 @ret_FloatInt()
// AARCH64-DAG: declare float @take_FloatInt(i64)
PROBE(DoubleInt)
// SYSV-DAG: declare { double, i32 } @ret_DoubleInt()
// SYSV-DAG: declare float @take_DoubleInt(double, i32)
// WIN64-DAG: declare void @ret_DoubleInt(ptr sret([16 x i8]) align 8)
// WIN64-DAG: declare float @take_DoubleInt(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_DoubleInt()
// AARCH64-DAG: declare float @take_DoubleInt([2 x i64])
PROBE(LongDouble)
// SYSV-DAG: declare { i64, double } @ret_LongDouble()
// SYSV-DAG: declare float @take_LongDouble(i64, double)
// WIN64-DAG: declare void @ret_LongDouble(ptr sret([16 x i8]) align 8)
// WIN64-DAG: declare float @take_LongDouble(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_LongDouble()
// AARCH64-DAG: declare float @take_LongDouble([2 x i64])
PROBE(Bytes3)
// SYSV-DAG: declare i32 @ret_Bytes3()
// SYSV-DAG: declare float @take_Bytes3(i32)
// WIN64-DAG: declare void @ret_Bytes3(ptr sret([3 x i8]) align 1)
// WIN64-DAG: declare float @take_Bytes3(ptr)
// AARCH64-DAG: declare i64 @ret_Bytes3()
// AARCH64-DAG: declare float @take_Bytes3(i64)
PROBE(Float5)
// SYSV-DAG: declare void @ret_Float5(ptr sret([20 x i8]) align 4)
// SYSV-DAG: declare float @take_Float5(ptr byval([20 x i8]) align 8)
// WIN64-DAG: declare void @ret_Float5(ptr sret([20 x i8]) align 4)
// WIN64-DAG: declare float @take_Float5(ptr)
// AARCH64-DAG: declare void @ret_Float5(ptr sret([20 x i8]) align 4)
// AARCH64-DAG: declare float @take_Float5(ptr)
PROBE(Nested)
// SYSV-DAG: declare { double, double } @ret_Nested()
// SYSV-DAG: declare float @take_Nested(double, double)
// WIN64-DAG: declare void @ret_Nested(ptr sret([16 x i8]) align 4)
// WIN64-DAG: declare float @take_Nested(ptr)
// AARCH64-DAG: declare [4 x float] @ret_Nested()
// AARCH64-DAG: declare float @take_Nested([4 x float])

// A vector and a matrix are passed as the structs above with the same elements.
PROBE(float2)
// SYSV-DAG: declare double @ret_float2()
// SYSV-DAG: declare float @take_float2(double)
// WIN64-DAG: declare i64 @ret_float2()
// WIN64-DAG: declare float @take_float2(i64)
// AARCH64-DAG: declare [2 x float] @ret_float2()
// AARCH64-DAG: declare float @take_float2([2 x float])
PROBE(float3)
// SYSV-DAG: declare { double, float } @ret_float3()
// SYSV-DAG: declare float @take_float3(double, float)
// WIN64-DAG: declare void @ret_float3(ptr sret([12 x i8]) align 4)
// WIN64-DAG: declare float @take_float3(ptr)
// AARCH64-DAG: declare [3 x float] @ret_float3()
// AARCH64-DAG: declare float @take_float3([3 x float])
PROBE(int3)
// SYSV-DAG: declare { i64, i32 } @ret_int3()
// SYSV-DAG: declare float @take_int3(i64, i32)
// WIN64-DAG: declare void @ret_int3(ptr sret([12 x i8]) align 4)
// WIN64-DAG: declare float @take_int3(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_int3()
// AARCH64-DAG: declare float @take_int3([2 x i64])
PROBE(float2x2)
// SYSV-DAG: declare { double, double } @ret_float2x2()
// SYSV-DAG: declare float @take_float2x2(double, double)
// WIN64-DAG: declare void @ret_float2x2(ptr sret([16 x i8]) align 4)
// WIN64-DAG: declare float @take_float2x2(ptr)
// AARCH64-DAG: declare [4 x float] @ret_float2x2()
// AARCH64-DAG: declare float @take_float2x2([4 x float])
PROBE(float3x4)
// SYSV-DAG: declare void @ret_float3x4(ptr sret([48 x i8]) align 4)
// SYSV-DAG: declare float @take_float3x4(ptr byval([48 x i8]) align 8)
// WIN64-DAG: declare void @ret_float3x4(ptr sret([48 x i8]) align 4)
// WIN64-DAG: declare float @take_float3x4(ptr)
// AARCH64-DAG: declare void @ret_float3x4(ptr sret([48 x i8]) align 4)
// AARCH64-DAG: declare float @take_float3x4(ptr)

// An array is passed as a struct that holds the array.
__extern_cpp float takeArray(float a[3]);
// SYSV-DAG: declare float @takeArray(double, float)
// WIN64-DAG: declare float @takeArray(ptr)
// AARCH64-DAG: declare float @takeArray([3 x float])
__extern_cpp float takeLargeArray(double a[3]);
// SYSV-DAG: declare float @takeLargeArray(ptr byval([24 x i8]) align 8)
// WIN64-DAG: declare float @takeLargeArray(ptr)
// AARCH64-DAG: declare float @takeLargeArray([3 x double])

// The System V convention passes an aggregate in registers only when all of it fits in the
// registers that the parameters before it have left: six general-purpose and eight vector
// registers, of which a hidden result pointer takes one.
__extern_cpp void manyIntegers(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, Long2 x, int64_t f, Int1 y);
// SYSV-DAG: declare void @manyIntegers(i64, i64, i64, i64, i64, ptr byval([16 x i8]) align 8, i64, ptr byval([4 x i8]) align 8)
// WIN64-DAG: declare void @manyIntegers(i64, i64, i64, i64, i64, ptr, i64, i32)
// AARCH64-DAG: declare void @manyIntegers(i64, i64, i64, i64, i64, [2 x i64], i64, i64)
__extern_cpp void manyFloats(double a, double b, double c, double d, double e, double f, double g, Double2 x, double h, Float2 y);
// SYSV-DAG: declare void @manyFloats(double, double, double, double, double, double, double, ptr byval([16 x i8]) align 8, double, ptr byval([8 x i8]) align 8)
// WIN64-DAG: declare void @manyFloats(double, double, double, double, double, double, double, ptr, double, i64)
// AARCH64-DAG: declare void @manyFloats(double, double, double, double, double, double, double, [2 x double], double, [2 x float])
__extern_cpp void manyMixed(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, int64_t f, LongDouble x, Double2 y);
// SYSV-DAG: declare void @manyMixed(i64, i64, i64, i64, i64, i64, ptr byval([16 x i8]) align 8, double, double)
// WIN64-DAG: declare void @manyMixed(i64, i64, i64, i64, i64, i64, ptr, ptr)
// AARCH64-DAG: declare void @manyMixed(i64, i64, i64, i64, i64, i64, [2 x i64], [2 x double])
__extern_cpp Long3 resultInMemory(int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, Long2 x);
// SYSV-DAG: declare void @resultInMemory(ptr sret([24 x i8]) align 8, i64, i64, i64, i64, i64, ptr byval([16 x i8]) align 8)
// WIN64-DAG: declare void @resultInMemory(ptr sret([24 x i8]) align 8, i64, i64, i64, i64, i64, ptr)
// AARCH64-DAG: declare void @resultInMemory(ptr sret([24 x i8]) align 8, i64, i64, i64, i64, i64, [2 x i64])

// A function that the module defines for native code takes a struct or an array by address,
// as the same function of the host C++ target does, and a vector by value. The function with
// the symbol follows the C convention and calls the function that holds the code.
export __extern_cpp LongDouble defined(Float3 s, float2 v, Double2 d)
// SYSV-DAG: define { i64, double } @defined(ptr noalias readonly %s, double %v, ptr noalias readonly %d)
// WIN64-DAG: define void @defined(ptr sret([16 x i8]) align 8 %0, ptr noalias readonly %s, i64 %v, ptr noalias readonly %d)
// AARCH64-DAG: define [2 x i64] @defined(ptr noalias readonly %s, [2 x float] %v, ptr noalias readonly %d)
{
    LongDouble r;
    r.a = int64_t(s.x + v.y);
    r.b = d.y;
    return r;
}

export __extern_cpp float callAll(Long2 l2, Double2 d2, LongDouble ld, Float2 f2, Int1 i1)
// SYSV-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
// WIN64-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
// AARCH64-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
{
    float r = 0;
    r += call_Float2() + call_Float3() + call_Double2() + call_Double3();
    r += call_Int1() + call_Int3() + call_Long2() + call_Long3();
    r += call_FloatInt() + call_DoubleInt() + call_LongDouble() + call_Bytes3();
    r += call_Float5() + call_Nested();
    r += call_float2() + call_float3() + call_int3() + call_float2x2() + call_float3x4();
    float a[3] = { 1, 2, 3 };
    double b[3] = { 1, 2, 3 };
    r += takeArray(a) + takeLargeArray(b);
    manyIntegers(1, 2, 3, 4, 5, l2, 6, i1);
    manyFloats(1, 2, 3, 4, 5, 6, 7, d2, 8, f2);
    manyMixed(1, 2, 3, 4, 5, 6, ld, d2);
    resultInMemory(1, 2, 3, 4, 5, l2);
    return r;
}

// A call says how it passes each argument as the declaration of its callee does. LLVM reads
// `byval` from the call alone when it decides whether the callee reads the stack variables of
// the caller, and it removes the stores that fill the copy when the call does not say it.
// SYSV-DAG: call void @ret_Long3(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// SYSV-DAG: call float @take_Long3(ptr byval([24 x i8]) align 8 %{{[0-9]+}})
// SYSV-DAG: call void @manyIntegers(i64 1, i64 2, i64 3, i64 4, i64 5, ptr byval([16 x i8]) align 8 %{{[0-9]+}}, i64 6, ptr byval([4 x i8]) align 8 %{{[0-9]+}})
// SYSV-DAG: call void @resultInMemory(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, i64 1, i64 2, i64 3, i64 4, i64 5, ptr byval([16 x i8]) align 8 %{{[0-9]+}})
// WIN64-DAG: call void @ret_Long3(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// WIN64-DAG: call float @take_Long3(ptr %{{[0-9]+}})
// WIN64-DAG: call void @resultInMemory(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, i64 1, i64 2, i64 3, i64 4, i64 5, ptr %{{[0-9]+}})
// AARCH64-DAG: call void @ret_Long3(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// AARCH64-DAG: call float @take_Long3(ptr %{{[0-9]+}})
// AARCH64-DAG: call void @resultInMemory(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, i64 1, i64 2, i64 3, i64 4, i64 5, [2 x i64] %{{[0-9]+}})
