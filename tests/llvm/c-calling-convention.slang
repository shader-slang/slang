//TEST:SIMPLE(filecheck=SYSV): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WIN64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple arm64-apple-macosx14.0
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-pc-windows-msvc
//TEST:SIMPLE(filecheck=ALIGN16): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc

// Checks the signatures that the LLVM back end gives to the functions that native code defines
// or calls. Each of them passes its values in the registers and in the memory where the C
// calling convention puts the values of the C function with the same parameters, where the C
// type of a Slang struct is the struct with the same fields, the C type of a vector is a
// struct of its elements, and the C type of a matrix is a struct of its rows. The LLVM type
// that stands for a register is not always the one that Clang writes: Clang passes the three
// bytes of `Bytes3` as an `i24` under the System V convention, and this back end as an `i32`.
// The lines for one prefix are the rules of one calling convention:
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

// Two floats: 8 bytes that hold only floating-point values.
struct Float2 { float x, y; }
// Three floats: 12 bytes, of which the last 4 take a register of their own.
struct Float3 { float x, y, z; }
// Two doubles: 16 bytes, the largest size that the System V convention passes in registers.
struct Double2 { double x, y; }
// Three doubles: 24 bytes, which travel in registers only on AArch64, where up to four fields
// of one floating-point type do.
struct Double3 { double x, y, z; }
// One integer that is narrower than a register.
struct Int1 { int a; }
// Three integers: 12 bytes, an odd number of 4-byte fields.
struct Int3 { int a, b, c; }
// Two 64-bit integers: 16 bytes that hold only integers.
struct Long2 { int64_t a, b; }
// Three 64-bit integers: 24 bytes, which every convention passes in memory.
struct Long3 { int64_t a, b, c; }
// A float and an integer in the same 8 bytes, which travel as an integer.
struct FloatInt { float a; int b; }
// A double and an integer: one 8-byte part of each kind, and padding at the end.
struct DoubleInt { double a; int b; }
// An integer and a double: one 8-byte part of each kind, in the other order.
struct LongDouble { int64_t a; double b; }
// Three bytes: a size that no register type has.
struct Bytes3 { int8_t a, b, c; }
// An array of five floats: more floating-point values than AArch64 passes in vector registers.
struct Float5 { float a[5]; }
// A struct inside a struct: four floats in all, which count as the fields of one aggregate.
struct Nested { Float3 dir; float scale; }
// Two floats with 4 bytes of padding between them, which the explicit offset leaves: each
// 8-byte part holds one float, and the padding keeps the two from counting as the fields of
// one floating-point aggregate on AArch64.
struct SpacedFloats { float a; [[vk::offset(8)]] float b; }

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
PROBE(SpacedFloats)
// SYSV-DAG: declare { float, float } @ret_SpacedFloats()
// SYSV-DAG: declare float @take_SpacedFloats(float, float)
// WIN64-DAG: declare void @ret_SpacedFloats(ptr sret([12 x i8]) align 4)
// WIN64-DAG: declare float @take_SpacedFloats(ptr)
// AARCH64-DAG: declare [2 x i64] @ret_SpacedFloats()
// AARCH64-DAG: declare float @take_SpacedFloats([2 x i64])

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

// A tuple is passed as a struct of its elements.
__extern_cpp float takeTuple(Tuple<int, float> t);
// SYSV-DAG: declare float @takeTuple(i64)
// WIN64-DAG: declare float @takeTuple(i64)
// AARCH64-DAG: declare float @takeTuple(i64)
__extern_cpp Tuple<double, double, double> retLargeTuple();
// SYSV-DAG: declare void @retLargeTuple(ptr sret([24 x i8]) align 8)
// WIN64-DAG: declare void @retLargeTuple(ptr sret([24 x i8]) align 8)
// AARCH64-DAG: declare [3 x double] @retLargeTuple()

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

// The initializer of a constant calls native code at the scope of the module, outside of every
// function. The back end runs these calls when the module is loaded, and each value crosses
// the boundary there as it does in a function.
__extern_cpp Long3 makeAtModuleScope();
__extern_cpp float takeAtModuleScope(Long3 v);
struct ModuleScopeConstants
{
    static const float fromNative = takeAtModuleScope(makeAtModuleScope());
}
// SYSV-DAG: call void @makeAtModuleScope(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// SYSV-DAG: call float @takeAtModuleScope(ptr byval([24 x i8]) align 8 %{{[0-9]+}})
// WIN64-DAG: call void @makeAtModuleScope(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// WIN64-DAG: call float @takeAtModuleScope(ptr %{{[0-9]+}})
// AARCH64-DAG: call void @makeAtModuleScope(ptr sret([24 x i8]) align 8 %{{[0-9]+}})
// AARCH64-DAG: call float @takeAtModuleScope(ptr %{{[0-9]+}})

// A function that the module defines for native code takes a struct or an array by address,
// as the same function of the host C++ target does, and a vector by value. The function with
// the symbol follows the C convention and calls the function that holds the code. `defined`
// returns a value made of one field of each parameter.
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

// A `[DllExport]` function takes a struct by value, as the same function of the host C++
// target does, and has the name of its declaration as its symbol. `exported` returns `s`
// scaled by `scale`. Whether an image for Windows marks the function `dllexport` depends on
// the kind of image, which this test does not check.
[DllExport]
Float3 exported(Float3 s, float scale)
// SYSV-DAG: define { double, float } @exported(double %0, float %1, float %2)
// WIN64-DAG: define {{(dllexport )?}}void @exported(ptr sret([12 x i8]) align 4 %0, ptr %1, float %2)
// AARCH64-DAG: define {{(dllexport )?}}[3 x float] @exported([3 x float] %0, float %1)
{
    Float3 r;
    r.x = s.x * scale;
    r.y = s.y * scale;
    r.z = s.z * scale;
    return r;
}

// A `[DllExport]` function takes an array by value as well, as the struct of its elements that
// stands for the array in C. `exportedArray` returns the sum of the elements of `values`.
[DllExport]
float exportedArray(float values[3])
// SYSV-DAG: define float @exportedArray(double %0, float %1)
// WIN64-DAG: define {{(dllexport )?}}float @exportedArray(ptr %0)
// AARCH64-DAG: define {{(dllexport )?}}float @exportedArray([3 x float] %0)
{
    return values[0] + values[1] + values[2];
}

// Calls every function that native code defines above, so that the module holds a call of each
// of them, and returns the sum of their results.
export __extern_cpp float callAll(Long2 l2, Double2 d2, LongDouble ld, Float2 f2, Int1 i1)
// SYSV-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
// WIN64-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
// AARCH64-DAG: define float @callAll(ptr noalias readonly %l2, ptr noalias readonly %d2, ptr noalias readonly %ld, ptr noalias readonly %f2, ptr noalias readonly %i1)
{
    float r = 0;
    r += call_Float2() + call_Float3() + call_Double2() + call_Double3();
    r += call_Int1() + call_Int3() + call_Long2() + call_Long3();
    r += call_FloatInt() + call_DoubleInt() + call_LongDouble() + call_Bytes3();
    r += call_Float5() + call_Nested() + call_SpacedFloats();
    r += call_float2() + call_float3() + call_int3() + call_float2x2() + call_float3x4();
    float a[3] = { 1, 2, 3 };
    double b[3] = { 1, 2, 3 };
    r += takeArray(a) + takeLargeArray(b);
    r += takeTuple(makeTuple(1, 2.0f)) + float(retLargeTuple()._0);
    manyIntegers(1, 2, 3, 4, 5, l2, 6, i1);
    manyFloats(1, 2, 3, 4, 5, 6, 7, d2, 8, f2);
    manyMixed(1, 2, 3, 4, 5, 6, ld, d2);
    resultInMemory(1, 2, 3, 4, 5, l2);
    return r + ModuleScopeConstants.fromNative;
}

// The Microsoft x64 convention requires the caller to align the copy of an aggregate that it
// passes by address to 16 bytes, whatever the alignment of its type is. The fields of an `Int3`
// are aligned to 4 bytes, and the copy that the call passes is aligned to 16.
export __extern_cpp float passCopy()
{
    Int3 v;
    v.a = 1;
    v.b = 2;
    v.c = 3;
    return take_Int3(v);
}
// ALIGN16-LABEL: define float @passCopy()
// ALIGN16: [[COPY:%[0-9]+]] = alloca i8, i32 16, align 16
// ALIGN16: call float @take_Int3(ptr [[COPY]])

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
