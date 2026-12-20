//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=SYSV): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=WIN64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=AARCH64): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu

// Checks the code that the LLVM back end emits for a `[DllImport]` function. The function has
// the body that `generateDllImportFuncs` gives it: the first time it runs, the body asks
// `slang-rt` for the library and for the address of the native function, and stores the address
// in a variable; it then calls the native function through the address. The `CHECK` lines
// follow that body, which is the same for every target. The call through the address passes
// each value where the C calling convention of the target puts it, as a call of a function
// that the module declares with `__extern_cpp` does (see `c-calling-convention.slang`). The
// `SYSV`, `WIN64` and `AARCH64` lines are the calls under the System V convention of x86-64,
// the Microsoft x64 convention and the convention of AArch64.
//
// `tools/slang-unit-test/unit-test-llvm-dll-import.cpp` runs a program with such imports
// against a library on the host; this test covers the conventions of the other targets.

struct Float2 { float x, y; }
struct Int3 { int a, b, c; }
struct Double3 { double x, y, z; }

// The variable that holds the address of a native function starts as null, and the names of
// the library and of the functions are constants of the module.
// CHECK: @{{[0-9]+}} = private global ptr null
// CHECK: @[[LIBRARY_NAME:[0-9]+]] = private unnamed_addr constant [15 x i8] c"native-library\00"
// CHECK: @[[ADD_INTS_NAME:[0-9]+]] = private unnamed_addr constant [8 x i8] c"addInts\00"
// CHECK: @[[TEXT_LENGTH_NAME:[0-9]+]] = private unnamed_addr constant [11 x i8] c"textLength\00"
// CHECK: @[[FROM_PROGRAM_NAME:[0-9]+]] = private unnamed_addr constant [12 x i8] c"fromProgram\00"

// The last argument of `_slang_rt_load_dll_func` is the size of the arguments of the native
// function, which is part of the name of a `stdcall` function on 32-bit Windows. Only the path
// on which the variable is null asks `slang-rt` for the address, and both paths then call
// through the address that the variable holds.
[DllImport("native-library", "addInts")]
int addInts(int a, int b);
// CHECK-LABEL: define private i32 @{{.*}}addInts{{.*}}(i32 %0, i32 %1)
// CHECK-NOT: call
// CHECK: %[[ADDRESS:[0-9]+]] = load ptr, ptr @[[VARIABLE:[0-9]+]]
// CHECK-NEXT: %[[IS_NULL:[0-9]+]] = icmp eq ptr %[[ADDRESS]], null
// CHECK-NEXT: br i1 %[[IS_NULL]], label %[[LOAD:[0-9]+]], label %[[CALL:[0-9]+]]
// CHECK: {{^}}[[LOAD]]:
// CHECK: %[[LIBRARY:[0-9]+]] = call ptr @_slang_rt_load_dll(ptr @[[LIBRARY_NAME]])
// CHECK: call ptr @_slang_rt_load_dll_func(ptr %[[LIBRARY]], ptr @[[ADD_INTS_NAME]], i32 8)
// CHECK: store ptr %{{[0-9]+}}, ptr @[[VARIABLE]]
// CHECK-NEXT: br label %[[CALL]]
// CHECK: {{^}}[[CALL]]:
// CHECK-NEXT: %[[CALLEE:[0-9]+]] = load ptr, ptr @[[VARIABLE]]
// CHECK-NEXT: %[[RESULT:[0-9]+]] = call i32 %[[CALLEE]](i32 %0, i32 %1)
// CHECK-NEXT: ret i32 %[[RESULT]]

// The caller extends an integer that is narrower than a register where the convention says
// that it does.
[DllImport("native-library", "narrow")]
bool narrow(int8_t a, uint16_t b, bool c);
// SYSV-LABEL: define private i1 @{{.*}}narrow{{.*}}(
// SYSV: call zeroext i1 %{{[0-9]+}}(i8 signext %0, i16 zeroext %1, i1 zeroext %2)
// WIN64-LABEL: define private i1 @{{.*}}narrow{{.*}}(
// WIN64: call zeroext i1 %{{[0-9]+}}(i8 %0, i16 %1, i1 zeroext %2)
// AARCH64-LABEL: define private i1 @{{.*}}narrow{{.*}}(
// AARCH64: call i1 %{{[0-9]+}}(i8 %0, i16 %1, i1 %2)

// A struct of two floats travels in one register.
[DllImport("native-library", "takeFloat2")]
float takeFloat2(Float2 v);
// SYSV-LABEL: define private float @{{.*}}takeFloat2{{.*}}(
// SYSV: call float %{{[0-9]+}}(double %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}takeFloat2{{.*}}(
// WIN64: call float %{{[0-9]+}}(i64 %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}takeFloat2{{.*}}(
// AARCH64: call float %{{[0-9]+}}([2 x float] %{{[0-9]+}})

// A struct of 12 bytes travels in two registers, or as the address of a copy.
[DllImport("native-library", "takeInt3")]
float takeInt3(Int3 v);
// SYSV-LABEL: define private float @{{.*}}takeInt3{{.*}}(
// SYSV: call float %{{[0-9]+}}(i64 %{{[0-9]+}}, i32 %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}takeInt3{{.*}}(
// WIN64: call float %{{[0-9]+}}(ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}takeInt3{{.*}}(
// AARCH64: call float %{{[0-9]+}}([2 x i64] %{{[0-9]+}})

// A struct of 24 bytes is copied to the stack, or passed as the address of a copy; AArch64
// passes its three floating-point fields in three registers.
[DllImport("native-library", "takeDouble3")]
float takeDouble3(Double3 v);
// SYSV-LABEL: define private float @{{.*}}takeDouble3{{.*}}(
// SYSV: call float %{{[0-9]+}}(ptr byval([24 x i8]) align 8 %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}takeDouble3{{.*}}(
// WIN64: call float %{{[0-9]+}}(ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}takeDouble3{{.*}}(
// AARCH64: call float %{{[0-9]+}}([3 x double] %{{[0-9]+}})

// A result comes back in registers, or through a hidden pointer to memory of the caller.
[DllImport("native-library", "makeInt3")]
Int3 makeInt3(int a);
// SYSV-LABEL: define private void @{{.*}}makeInt3{{.*}}(
// SYSV: call { i64, i32 } %{{[0-9]+}}(i32 %0)
// WIN64-LABEL: define private void @{{.*}}makeInt3{{.*}}(
// WIN64: call void %{{[0-9]+}}(ptr sret([12 x i8]) align 4 %{{[0-9]+}}, i32 %0)
// AARCH64-LABEL: define private void @{{.*}}makeInt3{{.*}}(
// AARCH64: call [2 x i64] %{{[0-9]+}}(i32 %0)

[DllImport("native-library", "makeDouble3")]
Double3 makeDouble3(double x);
// SYSV-LABEL: define private void @{{.*}}makeDouble3{{.*}}(
// SYSV: call void %{{[0-9]+}}(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, double %0)
// WIN64-LABEL: define private void @{{.*}}makeDouble3{{.*}}(
// WIN64: call void %{{[0-9]+}}(ptr sret([24 x i8]) align 8 %{{[0-9]+}}, double %0)
// AARCH64-LABEL: define private void @{{.*}}makeDouble3{{.*}}(
// AARCH64: call [3 x double] %{{[0-9]+}}(double %0)

// A vector is passed as a struct of its elements.
[DllImport("native-library", "takeVector")]
float takeVector(float3 v);
// SYSV-LABEL: define private float @{{.*}}takeVector{{.*}}(
// SYSV: call float %{{[0-9]+}}(double %{{[0-9]+}}, float %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}takeVector{{.*}}(
// WIN64: call float %{{[0-9]+}}(ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}takeVector{{.*}}(
// AARCH64: call float %{{[0-9]+}}([3 x float] %{{[0-9]+}})

// An array is passed as a struct of its elements.
[DllImport("native-library", "sumArray")]
float sumArray(float v[4]);
// SYSV-LABEL: define private float @{{.*}}sumArray{{.*}}(
// SYSV: call float %{{[0-9]+}}(double %{{[0-9]+}}, double %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}sumArray{{.*}}(
// WIN64: call float %{{[0-9]+}}(ptr %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}sumArray{{.*}}(
// AARCH64: call float %{{[0-9]+}}([4 x float] %{{[0-9]+}})

// A `String` is passed as a pointer to its bytes, which end with a zero.
[DllImport("native-library", "textLength")]
int textLength(String text);
// CHECK-LABEL: define private i32 @{{.*}}textLength{{.*}}(ptr %0)
// CHECK: call ptr @_slang_rt_load_dll_func(ptr %{{[0-9]+}}, ptr @[[TEXT_LENGTH_NAME]], i32 8)
// CHECK: %[[BYTES:[0-9]+]] = call ptr @_getNativeStringOfString(ptr %0)
// CHECK: call i32 %{{[0-9]+}}(ptr %[[BYTES]])

// An `out` or `inout` parameter is passed as the address of the variable of the caller.
[DllImport("native-library", "fill")]
void fill(out Int3 result, inout Double3 value);
// CHECK-LABEL: define private void @{{.*}}fill{{.*}}(
// CHECK: call void %{{[0-9]+}}(ptr %0, ptr %1)

// A pointer is passed as it is, also when it points to a struct that the program reads and
// writes through it.
struct ListNode { int value; ListNode* next; }
[DllImport("native-library", "nextNode")]
ListNode* nextNode(ListNode* node);
// CHECK-LABEL: define private ptr @{{.*}}nextNode{{.*}}(ptr %0)
// CHECK: call ptr %{{[0-9]+}}(ptr %0)

// A tuple is passed as the struct of its elements.
[DllImport("native-library", "sumTuple")]
float sumTuple(Tuple<int, float> value);
// SYSV-LABEL: define private float @{{.*}}sumTuple{{.*}}(
// SYSV: call float %{{[0-9]+}}(i64 %{{[0-9]+}})
// WIN64-LABEL: define private float @{{.*}}sumTuple{{.*}}(
// WIN64: call float %{{[0-9]+}}(i64 %{{[0-9]+}})
// AARCH64-LABEL: define private float @{{.*}}sumTuple{{.*}}(
// AARCH64: call float %{{[0-9]+}}(i64 %{{[0-9]+}})

// An import without a library name finds the function in the program itself, and passes a null
// library to `_slang_rt_load_dll_func`.
[DllImport("", "fromProgram")]
int fromProgram(int x);
// CHECK-LABEL: define private i32 @{{.*}}fromProgram{{.*}}(i32 %0)
// CHECK-NOT: @_slang_rt_load_dll(
// CHECK: call ptr @_slang_rt_load_dll_func(ptr null, ptr @[[FROM_PROGRAM_NAME]], i32 4)
// CHECK: call i32 %{{[0-9]+}}(i32 %0)

[noinline]
String makeText()
{
    return "made";
}

// CHECK-LABEL: define i32 @main()
export __extern_cpp int main()
{
    Float2 f2 = { 1, 2 };
    Int3 i3 = { 1, 2, 3 };
    Double3 d3 = { 1, 2, 3 };
    float r = float(addInts(1, 2));
    r += narrow(int8_t(-1), uint16_t(2), true) ? 1.0f : 0.0f;
    r += takeFloat2(f2) + takeInt3(i3) + takeDouble3(d3);
    r += float(makeInt3(4).b) + float(makeDouble3(5).z);
    r += takeVector(float3(1, 2, 3));
    float values[4] = { 1, 2, 3, 4 };
    r += sumArray(values);
    r += float(textLength(makeText()));
    fill(i3, d3);
    ListNode* node = nextNode(nullptr);
    if (node != nullptr)
        r += float(nextNode(node).value);
    r += sumTuple(makeTuple(2, 0.5f));
    r += float(fromProgram(i3.c));
    return int(r);
}

// The functions of `slang-rt` are functions that the module declares and calls by name.
// CHECK: declare ptr @_slang_rt_load_dll(ptr)
// CHECK: declare ptr @_slang_rt_load_dll_func(ptr, ptr, i32)
