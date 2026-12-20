//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(diag=MANAGED): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu -DMANAGED

// The LLVM back end reports a `[DllImport]` function whose signature native code cannot
// receive. The signature of an import rejects a managed type on every target; the test
// compiles that import only with `MANAGED`, because its error ends the compilation. The
// calling convention rejects a type that has no C representation that the back end can pass
// by value (see `c-calling-convention-unsupported-type.slang`).

// A struct that holds a `half`, which no implemented convention passes inside an aggregate.
struct HalfAndInt
{
    half h;
    int b;
}

#ifdef MANAGED
// An import cannot return a `String`, whose bytes native code would have to allocate.
[DllImport("native-library", "makeName")]
String makeName(int id);
/*MANAGED:
       ^^^^^^^^ type is not supported in a native function signature
       ^^^^^^^^ 'makeName' cannot use 'string' as a result
*/
#endif

[DllImport("native-library", "returnBoolVector")]
bool3 returnBoolVector(int a);
/*CHECK:
      ^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
      ^^^^^^^^^^^^^^^^ 'returnBoolVector' passes a value of type 'vector<bool,3>' to or from native code by value, and the type has no C representation that the current code generation target can pass
*/

[DllImport("native-library", "takeHalf")]
float takeHalf(HalfAndInt v);
/*CHECK:
      ^^^^^^^^ type cannot be passed to or from native code
      ^^^^^^^^ 'takeHalf' passes a value of type 'HalfAndInt' to or from native code by value
*/

// The address of such a value can cross the boundary, because nothing is passed by value.
[DllImport("native-library", "takeHalfAddress")]
float takeHalfAddress(HalfAndInt* v);

// The compiler inlines this import, so the call through the address of the native function
// is in `caller`, and the diagnostic names `caller`.
[ForceInline]
[DllImport("native-library", "takeDoubleHalf")]
float takeDoubleHalf(HalfAndInt v, HalfAndInt w);

// Calls the functions above, so that the compiler has to generate a call of each.
export __extern_cpp float caller(float x)
//CHECK:                  ^^^^^^ type cannot be passed to or from native code
//CHECK:                  ^^^^^^ 'caller' passes a value of type 'HalfAndInt' to or from native code by value
{
    HalfAndInt v;
    v.h = half(x);
    v.b = 2;
    float r = takeHalf(v) + takeHalfAddress(nullptr) + takeDoubleHalf(v, v);
    if (returnBoolVector(1).x)
        r += 1;
#ifdef MANAGED
    r += float(makeName(1).length);
#endif
    return r;
}
