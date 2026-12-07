//TEST:INTERPRET(filecheck=CHECK,exit-code=1):

// An array size of `1 << N` with `N = 32` has a target-defined value, so it is not a compile-time
// constant. The interpreter reports error E40012 for it, as the other targets do, instead of an
// internal error when the bytecode emitter reaches the unevaluated size. The same struct with
// `N = 3` runs.

struct Shifted<let N : int>
{
    int values[1 << N];
}

int validCount()
{
    Shifted<3> shifted;
    return shifted.values.getCount();
}

void main()
{
    Shifted<32> shifted;
    // CHECK-NOT: error[E99999]
    // CHECK-NOT: error[E99997]
    // CHECK: error[E40012]
    // CHECK-SAME: expected a compile-time constant
    printf("%d %d\n", validCount(), shifted.values.getCount());
}
