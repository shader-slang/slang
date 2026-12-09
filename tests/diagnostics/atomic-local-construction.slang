//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv

// Locally constructing a struct with an Atomic member emits an atomic store to a
// function-local destination. E41403 is reported at the member declaration because the
// synthesized constructor's member store carries the member's source location.
struct Test
{
    Atomic<int> test;
//CHECK:        ^^^^ invalid atomic destination
//CHECK:        ^^^^ destination is neither groupshared nor from a device buffer.
}

[shader("compute")]
[numthreads(1,1,1)]
public void main()
{
    Test t = Test(1);
}
