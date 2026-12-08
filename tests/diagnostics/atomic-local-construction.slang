//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv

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
