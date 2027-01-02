//TEST:SIMPLE(filecheck=EXTEND): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=EXTEND): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple arm64-apple-macosx14.0
//TEST:SIMPLE(filecheck=BOOL): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-pc-windows-msvc
//TEST:SIMPLE(filecheck=PLAIN): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-unknown-linux-gnu
//TEST:SIMPLE(filecheck=PLAIN): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple aarch64-pc-windows-msvc

// Checks how the LLVM back end passes a `bool` and an integer that is narrower than `int` to
// and from native code. A register is wider than such a value, and the calling conventions
// differ in who fills the rest of the register:
//
// - EXTEND, under the System V convention of x86-64 as Clang and GCC implement it, and under
//   the convention of macOS on AArch64, the caller extends an argument and the callee extends
//   its result to 32 bits, and the other side may rely on that.
// - BOOL, under the Microsoft x64 convention, only a `bool` is extended.
// - PLAIN, under the convention of Linux and Windows on AArch64, the rest of the register has
//   no defined value, and the side that reads the value extends it.
//
// The attributes `signext` and `zeroext` tell LLVM to extend the value. Each line is what
// Clang emits for the C function with the same parameters.

__extern_cpp bool takeBool(bool v);
// EXTEND-DAG: declare zeroext i1 @takeBool(i1 zeroext)
// BOOL-DAG: declare zeroext i1 @takeBool(i1 zeroext)
// PLAIN-DAG: declare i1 @takeBool(i1)

__extern_cpp int8_t takeInt8(int8_t v);
// EXTEND-DAG: declare signext i8 @takeInt8(i8 signext)
// BOOL-DAG: declare i8 @takeInt8(i8)
// PLAIN-DAG: declare i8 @takeInt8(i8)

__extern_cpp uint8_t takeUInt8(uint8_t v);
// EXTEND-DAG: declare zeroext i8 @takeUInt8(i8 zeroext)
// BOOL-DAG: declare i8 @takeUInt8(i8)
// PLAIN-DAG: declare i8 @takeUInt8(i8)

__extern_cpp int16_t takeInt16(int16_t v);
// EXTEND-DAG: declare signext i16 @takeInt16(i16 signext)
// BOOL-DAG: declare i16 @takeInt16(i16)
// PLAIN-DAG: declare i16 @takeInt16(i16)

__extern_cpp uint16_t takeUInt16(uint16_t v);
// EXTEND-DAG: declare zeroext i16 @takeUInt16(i16 zeroext)
// BOOL-DAG: declare i16 @takeUInt16(i16)
// PLAIN-DAG: declare i16 @takeUInt16(i16)

__extern_cpp int takeInt(int v);
// EXTEND-DAG: declare i32 @takeInt(i32)
// BOOL-DAG: declare i32 @takeInt(i32)
// PLAIN-DAG: declare i32 @takeInt(i32)

// A function that the module defines has the same attributes: it relies on the caller for its
// parameters and extends its result. `defined` returns `a` or the low byte of `b`, as `c` says.
export __extern_cpp int8_t defined(int8_t a, uint16_t b, bool c)
// EXTEND-DAG: define signext i8 @defined(i8 signext %a, i16 zeroext %b, i1 zeroext %c)
// BOOL-DAG: define i8 @defined(i8 %a, i16 %b, i1 zeroext %c)
// PLAIN-DAG: define i8 @defined(i8 %a, i16 %b, i1 %c)
{
    return c ? a : int8_t(b);
}

// Calls every function that native code defines above with a value made from `x`, so that the
// module holds a call of each of them, and returns the sum of their results.
export __extern_cpp int callAll(int x)
{
    int r = takeInt8(int8_t(x)) + takeUInt8(uint8_t(x)) + takeInt16(int16_t(x)) +
            takeUInt16(uint16_t(x)) + takeInt(x);
    if (takeBool(x > 0))
        r += 1;
    return r;
}

// A call has the attributes of the declaration of its callee.
// EXTEND-DAG: call signext i8 @takeInt8(i8 signext %{{[0-9]+}})
// EXTEND-DAG: call zeroext i16 @takeUInt16(i16 zeroext %{{[0-9]+}})
// EXTEND-DAG: call zeroext i1 @takeBool(i1 zeroext %{{[0-9]+}})
// BOOL-DAG: call i8 @takeInt8(i8 %{{[0-9]+}})
// BOOL-DAG: call zeroext i1 @takeBool(i1 zeroext %{{[0-9]+}})
// PLAIN-DAG: call i8 @takeInt8(i8 %{{[0-9]+}})
// PLAIN-DAG: call i1 @takeBool(i1 %{{[0-9]+}})
