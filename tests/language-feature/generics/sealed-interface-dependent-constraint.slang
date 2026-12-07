//TEST:SIMPLE(filecheck=CHECK): -target spirv

[sealed]
interface ITag {}

struct Box<T> {}

ITag asTag<T>(Box<T> box) where Box<T> : ITag
{
    return box;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain() {}

// CHECK: OpEntryPoint GLCompute
