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
//CHECK:           ^^^^^^^^^^^^^^^^ 'returnBoolVector' passes a value of type 'vector<bool,3>' to or from native code by value, and the type has no C representation that the current code generation target can pass

__extern_cpp float takeHalf(HalfAndInt v);
//CHECK:           ^^^^^^^^ type cannot be passed to or from native code
//CHECK:           ^^^^^^^^ 'takeHalf' passes a value of type 'HalfAndInt' to or from native code by value

// The address of such a value can cross the boundary, because nothing is passed by value.
__extern_cpp float takeHalfAddress(HalfAndInt* v);

// Calls the three functions above, so that the compiler has to generate a call of each.
export __extern_cpp float caller(float x)
{
    HalfAndInt v;
    v.h = half(x);
    v.b = 2;
    float r = takeHalf(v) + takeHalfAddress(nullptr);
    if (returnBoolVector(1).x)
        r += 1;
    return r;
}
