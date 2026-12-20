//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(diag=MANAGED): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu -DMANAGED

// The LLVM back end reports a `[DllExport]` function whose signature native code cannot
// pass. The signature of an export rejects a managed type on every target; the test compiles
// that export only with `MANAGED`, because its error ends the compilation. The calling
// convention rejects a type that has no C representation that the back end can pass by value
// (see `c-calling-convention-unsupported-type.slang`), and it reports the error at the
// `[DllExport]` function, although the function that native code calls is a wrapper that the
// compiler generates.

// A struct that holds a `half`, which no implemented convention passes inside an aggregate.
struct HalfAndInt
{
    half h;
    int b;
}

#ifdef MANAGED
// An export cannot return a `String`, whose bytes native code would have to release.
[DllExport]
export String makeName(int id)
/*MANAGED:
              ^^^^^^^^ type is not supported in a native function signature
              ^^^^^^^^ 'makeName' cannot use 'string' as a result
*/
{
    return "name";
}
#endif

[DllExport]
export bool3 returnBoolVector(int a)
/*CHECK:
             ^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
             ^^^^^^^^^^^^^^^^ 'returnBoolVector' passes a value of type 'vector<bool,3>' to or from native code, and the type has no C representation that the current code generation target can pass
*/
{
    return bool3(a > 0, a > 1, a > 2);
}

[DllExport]
export float takeHalf(HalfAndInt v)
/*CHECK:
             ^^^^^^^^ type cannot be passed to or from native code
             ^^^^^^^^ 'takeHalf' passes a value of type 'HalfAndInt' to or from native code
*/
{
    return float(v.h) + float(v.b);
}

// Native code owns the memory behind an `out`, an `inout` or a `__borrow` parameter, where it
// does not keep a vector of `bool` as the generated code does.
[DllExport]
export void fillBoolVector(out bool3 v)
/*CHECK:
            ^^^^^^^^^^^^^^ type cannot be passed to or from native code
            ^^^^^^^^^^^^^^ 'fillBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/
{
    v = bool3(true, false, true);
}

[DllExport]
export void updateBoolVector(inout bool3 v)
/*CHECK:
            ^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
            ^^^^^^^^^^^^^^^^ 'updateBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/
{
    v.x = !v.x;
}

[DllExport]
export int readBoolVector(__borrow bool3 v)
/*CHECK:
           ^^^^^^^^^^^^^^ type cannot be passed to or from native code
           ^^^^^^^^^^^^^^ 'readBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/
{
    return v.y ? 1 : 0;
}

// The address of such a value can cross the boundary, because nothing is passed by value.
[DllExport]
export float takeHalfAddress(HalfAndInt* v)
{
    return float(v.b);
}
