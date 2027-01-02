//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple i686-unknown-linux-gnu

// The compiler implements the C calling convention of x86-64 and of AArch64. On another
// target, such as 32-bit x86 here, it does not know how native code passes an aggregate, a
// `bool` or an integer that is narrower than `int`, and it reports a function that passes one
// to or from native code instead of generating a call that native code may not understand.

// An aggregate of a float and an integer, which each convention passes by its own rule.
struct Pair
{
    float a;
    int b;
}

__extern_cpp float takePair(Pair p);
//CHECK:           ^^^^^^^^ C calling convention is not supported on this target
//CHECK:           ^^^^^^^^ 'takePair' passes a value of type 'Pair' to or from native code, and the compiler implements the C calling convention only for x86-64 and AArch64, not for target 'i686-unknown-linux-gnu'

__extern_cpp float2 returnVector(int a);
//CHECK:            ^^^^^^^^^^^^ C calling convention is not supported on this target
//CHECK:            ^^^^^^^^^^^^ 'returnVector' passes a value of type 'vector<float,2>' to or from native code

__extern_cpp bool takeBool(bool b);
//CHECK:          ^^^^^^^^ C calling convention is not supported on this target
//CHECK:          ^^^^^^^^ 'takeBool' passes a value of type 'bool' to or from native code

// A signature of pointers, floating-point values and integers of at least 32 bits needs no
// rule of a convention from the compiler: LLVM passes such values as the C convention of the
// target says, so this function needs no diagnostic.
__extern_cpp int takeInt(int a, float* p, double d);

// Calls the four functions above, so that the compiler has to generate a call of each.
export __extern_cpp float caller(float x)
{
    Pair p;
    p.a = x;
    p.b = 1;
    float r = takePair(p) + returnVector(1).x;
    if (takeBool(x > 0))
        r += 1;
    return r + takeInt(1, nullptr, 2.0);
}
