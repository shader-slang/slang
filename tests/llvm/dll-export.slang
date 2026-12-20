//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=SYSV): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WIN64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=DARWIN): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple arm64-apple-macosx

// Checks the code that the LLVM back end emits for a `[DllExport]` function. Native code finds
// the function by its name and calls it as the C calling convention of the target says, so the
// module defines a function with that name and that signature, which converts its parameters
// and calls the function that the program wrote. The `CHECK` lines follow what is the same
// for every target. The `SYSV`, `WIN64` and `AARCH64` lines are the signatures under the
// System V convention of x86-64, the Microsoft x64 convention and the convention of AArch64,
// as for a function that the module defines with `export __extern_cpp` (see
// `c-calling-convention.slang`), except that a `[DllExport]` function takes a struct by value.
//
// An image for Windows lists its exports one by one, so the function has the `dllexport`
// storage class there, whatever image its code becomes a part of. An image of the other
// formats exports the functions that are visible outside of the module, so the function has
// no storage class there (`DARWIN` and the other lines).
//
// The unit tests `llvmDllExport`, `llvmDllImport` and `llvmDllExportHostCallable` call such
// functions on the host; this test covers the conventions of the other targets.

// A struct of 8 bytes that holds floating-point values only.
struct Float2 { float x, y; }
// A struct of 12 bytes that holds integers only.
struct Int3 { int a, b, c; }
// A struct of 24 bytes, which is more than the conventions of x86-64 pass in registers.
struct Double3 { double x, y, z; }

// A function of scalars has the signature that it declares.
[DllExport]
export int addInts(int a, int b)
{
    return a + b;
}
// CHECK-LABEL: define i32 @addInts(i32 %0, i32 %1)
// WIN64-LABEL: define dllexport i32 @addInts(i32 %0, i32 %1)
// DARWIN-LABEL: define i32 @addInts(i32 %0, i32 %1)

// The function that the program wrote keeps its code and is not visible outside the module.
// CHECK: define private i32 @addInts.{{[0-9]+}}(i32 %a, i32 %b)
// WIN64: define private i32 @addInts.{{[0-9]+}}(i32 %a, i32 %b)

// The caller has extended an integer that is narrower than a register where the convention
// says that it does, and the function extends its result in the same way.
[DllExport]
export bool narrow(int8_t a, uint16_t b, bool c)
{
    return c && a < 0 && b > 0;
}
// SYSV-LABEL: define zeroext i1 @narrow(i8 signext %0, i16 zeroext %1, i1 zeroext %2)
// WIN64-LABEL: define dllexport zeroext i1 @narrow(i8 %0, i16 %1, i1 zeroext %2)
// AARCH64-LABEL: define i1 @narrow(i8 %0, i16 %1, i1 %2)
// DARWIN-LABEL: define zeroext i1 @narrow(i8 signext %0, i16 zeroext %1, i1 zeroext %2)

// A struct of two floats arrives in one register.
[DllExport]
export float takeFloat2(Float2 v)
{
    return v.x + v.y;
}
// SYSV-LABEL: define float @takeFloat2(double %0)
// WIN64-LABEL: define dllexport float @takeFloat2(i64 %0)
// AARCH64-LABEL: define float @takeFloat2([2 x float] %0)

// A struct of 12 bytes arrives in two registers, or as the address of a copy.
[DllExport]
export float takeInt3(Int3 v)
{
    return float(v.a + v.b + v.c);
}
// SYSV-LABEL: define float @takeInt3(i64 %0, i32 %1)
// WIN64-LABEL: define dllexport float @takeInt3(ptr %0)
// AARCH64-LABEL: define float @takeInt3([2 x i64] %0)

// A struct of 24 bytes arrives on the stack, or as the address of a copy; AArch64 passes its
// three floating-point fields in three registers.
[DllExport]
export float takeDouble3(Double3 v)
{
    return float(v.x + v.y + v.z);
}
// SYSV-LABEL: define float @takeDouble3(ptr byval([24 x i8]) align 8 %0)
// WIN64-LABEL: define dllexport float @takeDouble3(ptr %0)
// AARCH64-LABEL: define float @takeDouble3([3 x double] %0)

// A result leaves in registers, or through a hidden pointer to memory of the caller.
[DllExport]
export Int3 makeInt3(int a)
{
    Int3 result = { a, a + 1, a + 2 };
    return result;
}
// SYSV-LABEL: define { i64, i32 } @makeInt3(i32 %0)
// WIN64-LABEL: define dllexport void @makeInt3(ptr sret([12 x i8]) align 4 %0, i32 %1)
// AARCH64-LABEL: define [2 x i64] @makeInt3(i32 %0)

[DllExport]
export Double3 makeDouble3(double x)
{
    Double3 result = { x, x + 1.0, x + 2.0 };
    return result;
}
// SYSV-LABEL: define void @makeDouble3(ptr sret([24 x i8]) align 8 %0, double %1)
// WIN64-LABEL: define dllexport void @makeDouble3(ptr sret([24 x i8]) align 8 %0, double %1)
// AARCH64-LABEL: define [3 x double] @makeDouble3(double %0)

// A vector is a struct of its elements, as a parameter and as a result.
[DllExport]
export float3 scaleVector(float3 v, float factor)
{
    return v * factor;
}
// SYSV-LABEL: define { double, float } @scaleVector(double %0, float %1, float %2)
// WIN64-LABEL: define dllexport void @scaleVector(ptr sret([12 x i8]) align 4 %0, ptr %1, float %2)
// AARCH64-LABEL: define [3 x float] @scaleVector([3 x float] %0, float %1)

// An array is a struct of its elements as a parameter. As a result, it leaves through an
// additional pointer at the end of the parameters, as it leaves a function that the module
// defines with `export __extern_cpp`.
[DllExport]
export float sumArray(float v[4])
{
    return v[0] + v[1] + v[2] + v[3];
}
// SYSV-LABEL: define float @sumArray(double %0, double %1)
// WIN64-LABEL: define dllexport float @sumArray(ptr %0)
// AARCH64-LABEL: define float @sumArray([4 x float] %0)

[DllExport]
export int[3] makeArray(int a)
{
    int result[3] = { a, a + 1, a + 2 };
    return result;
}
// CHECK-LABEL: define void @makeArray(i32 %0, ptr {{.*}}%1)
// WIN64-LABEL: define dllexport void @makeArray(i32 %0, ptr {{.*}}%1)

// Native code passes a `String` as a pointer to its bytes, which end with a zero. The
// function makes a string of its own from them, which it releases before it returns.
[DllExport]
export int textLength(String text)
{
    return text.length;
}
// CHECK-LABEL: define i32 @textLength(ptr %0)
// CHECK: %[[TEXT:[0-9]+]] = call ptr @_makeStringFromNativeString(ptr %0)
// CHECK: %[[LENGTH:[0-9]+]] = call i32 @textLength.{{[0-9]+}}(ptr %[[TEXT]])
// CHECK: call void @_releaseRuntimeArrayObject(ptr %[[TEXT]])
// CHECK: ret i32 %[[LENGTH]]
// WIN64-LABEL: define dllexport i32 @textLength(ptr %0)

// A `NativeString` is the pointer itself, as a parameter and as a result.
[DllExport]
export NativeString echoText(NativeString text)
{
    return text;
}
// CHECK-LABEL: define ptr @echoText(ptr %0)
// CHECK: %[[ECHO:[0-9]+]] = call ptr @echoText.{{[0-9]+}}(ptr %0)
// CHECK: ret ptr %[[ECHO]]

// An `out` or `inout` parameter is the address of the variable of the caller.
[DllExport]
export void fill(out Int3 result, inout Double3 value)
{
    result = makeInt3(1);
    value.x = value.x + 1.0;
}
// CHECK-LABEL: define void @fill(ptr {{.*}}%0, ptr {{.*}}%1)

// A struct that the functions reach only through a pointer.
struct ListNode { int value; ListNode* next; }

// A pointer is passed as it is.
[DllExport]
export ListNode* nextNode(ListNode* node)
{
    return node.next;
}
// CHECK-LABEL: define ptr @nextNode(ptr %0)

// A tuple is the struct of its elements.
[DllExport]
export float sumTuple(Tuple<int, float> value)
{
    return float(value._0) + value._1;
}
// SYSV-LABEL: define float @sumTuple(i64 %0)
// WIN64-LABEL: define dllexport float @sumTuple(i64 %0)
// AARCH64-LABEL: define float @sumTuple(i64 %0)

// A function whose body is the text of LLVM instructions has no symbol of its own: the back
// end inlines it into its callers, as the C++ based target expands such a function where it is
// called. The function with the native signature is one of those callers, and has the symbol.
[DllExport]
export int addInline(int a, int b)
{
    __intrinsic_asm R"(
        %result = add $0, $_1
        ret i32 %result
    )";
}
// CHECK-LABEL: define i32 @addInline(i32 %0, i32 %1)
// WIN64-LABEL: define dllexport i32 @addInline(i32 %0, i32 %1)

// A function that is visible outside the module without `[DllExport]` is not exported from an
// executable for Windows.
export __extern_cpp int notExported(int a)
{
    return a;
}
// WIN64-LABEL: define i32 @notExported(i32 %a)
