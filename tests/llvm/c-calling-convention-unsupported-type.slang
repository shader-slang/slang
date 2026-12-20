//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu

// A few types have no C representation that the LLVM back end can pass by value: it holds a
// vector of `bool` as bits and not as the bytes that C has, and no calling convention that the
// compiler implements says how a `half` inside a struct travels. The compiler reports a
// function that passes such a type to or from native code.

// A struct that holds a `half`, which no implemented convention passes inside an aggregate.
struct HalfAndInt
{
    half h;
    int b;
}

__extern_cpp bool3 returnBoolVector(int a);
//CHECK:           ^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
//CHECK:           ^^^^^^^^^^^^^^^^ 'returnBoolVector' passes a value of type 'vector<bool,3>' to or from native code, and the type has no C representation that the current code generation target can pass

__extern_cpp float takeHalf(HalfAndInt v);
//CHECK:           ^^^^^^^^ type cannot be passed to or from native code
//CHECK:           ^^^^^^^^ 'takeHalf' passes a value of type 'HalfAndInt' to or from native code, and the type has no C representation

// The address of such a value can cross the boundary, because nothing is passed by value.
__extern_cpp float takeHalfAddress(HalfAndInt* v);

// A struct that holds a vector of `bool`.
struct IntAndBoolVector
{
    int count;
    bool3 bits;
}

// Native code writes an `out` parameter into the memory of the argument, and that memory holds
// a vector of `bool` as bits, so such a vector cannot cross behind an `out` parameter either.
__extern_cpp void fillBoolVector(out bool3 flags);
//CHECK:          ^^^^^^^^^^^^^^ type cannot be passed to or from native code
//CHECK:          ^^^^^^^^^^^^^^ 'fillBoolVector' passes a value of type 'vector<bool,3>' to or from native code

// A function that the module defines takes a struct by address, so native code would read the
// vector of `bool` from the memory of its own struct.
export __extern_cpp int countBits(IntAndBoolVector v)
//CHECK:                ^^^^^^^^^ type cannot be passed to or from native code
//CHECK:                ^^^^^^^^^ 'countBits' passes a value of type 'vector<bool,3>' to or from native code
{
    return v.count + (v.bits.x ? 1 : 0);
}

// Calls the declared functions above, so that the compiler has to generate a call of each.
export __extern_cpp float caller(float x)
{
    HalfAndInt v;
    v.h = half(x);
    v.b = 2;
    float r = takeHalf(v) + takeHalfAddress(nullptr);
    if (returnBoolVector(1).x)
        r += 1;
    bool3 flags;
    fillBoolVector(flags);
    if (flags.y)
        r += 1;
    return r;
}
