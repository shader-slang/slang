//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -O0

// A `static const` whose initializer calls a function that returns an array. The value of such a
// constant is a call outside of every function, which the LLVM emitter evaluates in the global
// constructor. The constructor has to call the function: a temporary variable that receives the
// array through an `out` parameter cannot be filled outside of a function.

// `makeRamp` returns the three values `base`, `base + 1` and `base + 2`.
int[3] makeRamp(int base)
{
    int result[3];
    for (int i = 0; i < 3; i++)
        result[i] = base + i;
    return result;
}

// `makeMat` returns a matrix, which is an array of vectors on the LLVM target.
int2x2 makeMat(int base)
{
    return int2x2(base, base + 1, base + 2, base + 3);
}

// `main` returns a value computed from an element of each constant.
export __extern_cpp int main()
{
    static const int kRamp[3] = makeRamp(1);
    static const int2x2 kMat = makeMat(5);
    return kRamp[2] * 10 + kMat[1][1];
}

// CHECK-LABEL: define internal void @__slang_global_constructor()
// CHECK-DAG: call void @{{.*}}makeRamp{{.*}}(i32 1, ptr
// CHECK-DAG: call void @{{.*}}makeMat{{.*}}(i32 5, ptr
