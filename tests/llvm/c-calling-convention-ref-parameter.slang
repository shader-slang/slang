//TEST:SIMPLE(filecheck=IR): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0 -llvm-target-triple x86_64-unknown-linux-gnu
//TEST:SIMPLE(diag=LAYOUT): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu -fvk-use-scalar-layout
//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu -DBOOL_VECTOR

// A `ref` parameter of a function at the native boundary is the address of the argument
// itself: native code reads and writes the variable of the caller. The generated code cannot
// pass the address of a copy in the C layout instead, as it does for an `inout` parameter, so
// the compiler reports a `ref` parameter whose argument does not hold what C expects.
//
// The first run has no such parameter, and checks that the address of the argument crosses
// the boundary. The second run has a layout option that moves the fields of `Outer`. The
// third run adds the functions that take a vector of `bool`, which LLVM generated code keeps
// in memory as packed bits.

// With `-fvk-use-scalar-layout`, `z` follows `b` at offset 5 in the memory of the program,
// and it is at offset 8 in C (see `c-calling-convention-layout-option.slang`).
struct Inner
{
    int a;
    uint8_t b;
}

struct Outer
{
    Inner inner;
    uint8_t z;
    int64_t p;
}

__extern_cpp void updateOuter(__ref Outer o);
//LAYOUT:         ^^^^^^^^^^^ type cannot be passed to or from native code
//LAYOUT:         ^^^^^^^^^^^ 'updateOuter' passes a value of type 'Outer' to or from native code

// A function that the module defines writes to the variable of the native caller.
export __extern_cpp void clearOuter(__ref Outer o)
//LAYOUT:                ^^^^^^^^^^ type cannot be passed to or from native code
//LAYOUT:                ^^^^^^^^^^ 'clearOuter' passes a value of type 'Outer' to or from native code
// IR-LABEL: define void @clearOuter(ptr %o)
// IR: %[[Z:[0-9]+]] = getelementptr i8, ptr %o, i32 8
// IR: store i8 0, ptr %[[Z]]
{
    o.z = 0;
}

[DllImport("native-library", "importedUpdateOuter")]
void importedUpdateOuter(__ref Outer o);
/*LAYOUT:
     ^^^^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
     ^^^^^^^^^^^^^^^^^^^ 'importedUpdateOuter' passes a value of type 'Outer' to or from native code
*/
// IR-LABEL: define private void @{{.*}}importedUpdateOuter{{.*}}(ptr %0)
// IR: call void %{{[0-9]+}}(ptr %0)

// An `inout` parameter of the same type crosses the boundary with every layout, because the
// generated code passes the address of a copy where the layout differs.
__extern_cpp void updateOuterCopy(inout Outer o);

// Passes the variable `o` to the three native functions.
export __extern_cpp int64_t callUpdateOuter(int a)
// IR-LABEL: define i64 @callUpdateOuter(i32 %a)
// IR: call void @updateOuter(ptr %o)
// IR: call void @{{.*}}importedUpdateOuter{{.*}}(ptr %o)
// IR: call void @updateOuterCopy(ptr %o)
{
    Outer o;
    o.inner.a = a;
    o.inner.b = 1;
    o.z = 2;
    o.p = 3;
    updateOuter(o);
    importedUpdateOuter(o);
    updateOuterCopy(o);
    return int64_t(o.z) + o.p;
}

#ifdef BOOL_VECTOR
// A struct that holds a vector of `bool`.
struct IntAndBoolVector
{
    int count;
    bool3 bits;
}

__extern_cpp void writeBoolVector(__ref bool3 flags);
//CHECK:          ^^^^^^^^^^^^^^^ type cannot be passed to or from native code
//CHECK:          ^^^^^^^^^^^^^^^ 'writeBoolVector' passes a value of type 'vector<bool,3>' to or from native code

export __extern_cpp void setBoolVectorField(__ref IntAndBoolVector v)
//CHECK:                 ^^^^^^^^^^^^^^^^^^ type cannot be passed to or from native code
//CHECK:                 ^^^^^^^^^^^^^^^^^^ 'setBoolVectorField' passes a value of type 'vector<bool,3>' to or from native code
{
    v.bits.z = true;
}

// Calls the declared function above, so that the compiler has to generate a call of it.
export __extern_cpp bool callWriteBoolVector()
{
    bool3 flags = bool3(false, true, false);
    writeBoolVector(flags);
    return flags.z;
}
#endif
