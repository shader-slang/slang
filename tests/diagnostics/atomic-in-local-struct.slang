//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv

// Constructing a struct that has an `Atomic<T>` field in a function-local
// variable stores to a function-local atomic, which is neither groupshared
// nor from a device buffer. See issue #10097.

struct Test {
    Atomic<int> test;
//CHECK:        ^^^^ invalid atomic destination
//CHECK:        ^^^^ cannot perform atomic operation because destination is neither groupshared nor from a device buffer.
}

RWStructuredBuffer<Test> data;

[shader("compute")]
[numthreads(1,1,1)]
public void main() {
    Test t = Test(1);
    data[0].test.increment();
}
