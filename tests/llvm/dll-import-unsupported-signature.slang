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
      ^^^^^^^^^^^^^^^^ 'returnBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/

[DllImport("native-library", "takeHalf")]
float takeHalf(HalfAndInt v);
/*CHECK:
      ^^^^^^^^ type cannot be passed to or from native code
      ^^^^^^^^ 'takeHalf' passes a value of type 'HalfAndInt' to or from native code
*/

// The address of such a value can cross the boundary, because nothing is passed by value.
[DllImport("native-library", "takeHalfAddress")]
float takeHalfAddress(HalfAndInt* v);

// Native code uses the memory of the argument of an `inout` or a `__borrow` parameter, which
// holds a vector of `bool` as packed bits.
[DllImport("native-library", "updateBoolVector")]
void updateBoolVector(inout bool3 v);
/*CHECK:
     ^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
     ^^^^^^^^^^^^^^^^ 'updateBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/

[DllImport("native-library", "readBoolVector")]
int readBoolVector(__borrow bool3 v);
/*CHECK:
    ^^^^^^^^^^^^^^ type cannot be passed to or from native code
    ^^^^^^^^^^^^^^ 'readBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/

// A `ref` parameter is the address of the argument itself, so native code uses that memory as
// well, also when the vector of `bool` is a field of the argument.
struct IntAndBoolVector
{
    int count;
    bool3 bits;
}

[DllImport("native-library", "writeBoolVector")]
void writeBoolVector(__ref bool3 v);
/*CHECK:
     ^^^^^^^^^^^^^^^ type cannot be passed to or from native code
     ^^^^^^^^^^^^^^^ 'writeBoolVector' passes a value of type 'vector<bool,3>' to or from native code
*/

[DllImport("native-library", "writeBoolVectorField")]
void writeBoolVectorField(__ref IntAndBoolVector v);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
     ^^^^^^^^^^^^^^^^^^^^ 'writeBoolVectorField' passes a value of type 'vector<bool,3>' to or from native code
*/

// The compiler inlines these imports, so the call through the address of the native function
// is in the code that calls the import. The diagnostic points at the call of the import, and
// names the function or the global variable whose code the call is in.
[ForceInline]
[DllImport("native-library", "takeDoubleHalf")]
float takeDoubleHalf(HalfAndInt v, HalfAndInt w);

[ForceInline]
[DllImport("native-library", "makeBoolVector")]
bool2 makeBoolVector(int a);

static bool2 gFlags = makeBoolVector(1);
//CHECK:                            ^ type cannot be passed to or from native code
//CHECK:                            ^ 'gFlags' passes a value of type 'vector<bool,2>' to or from native code

// Calls the functions above, so that the compiler has to generate a call of each.
export __extern_cpp float caller(float x)
{
    HalfAndInt v;
    v.h = half(x);
    v.b = 2;
    float r = takeHalf(v) + takeHalfAddress(nullptr) + takeDoubleHalf(v, v);
//CHECK:                                                             ^ type cannot be passed to or from native code
//CHECK:                                                             ^ 'caller' passes a value of type 'HalfAndInt' to or from native code
    if (returnBoolVector(1).x)
        r += 1;
    if (gFlags.x)
        r += 1;
    bool3 flags = bool3(true, false, true);
    updateBoolVector(flags);
    r += float(readBoolVector(flags));
    writeBoolVector(flags);
    IntAndBoolVector counted;
    counted.count = 1;
    counted.bits = flags;
    writeBoolVectorField(counted);
    r += float(counted.count);
#ifdef MANAGED
    r += float(makeName(1).length);
#endif
    return r;
}
