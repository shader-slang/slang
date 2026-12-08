//TEST:SIMPLE(filecheck=CHECK): -target spirv
//CHECK: OpEntryPoint
//CHECK: OpAtomicIIncrement

struct Test {
    Atomic<int> test;
}

RWStructuredBuffer<Test> data;

[shader("compute")]
[numthreads(1,1,1)]
public void main() {
    data[0].test.increment();
}
