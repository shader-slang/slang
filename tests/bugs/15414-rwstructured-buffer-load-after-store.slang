//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry main -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry main -stage compute -line-directive-mode none -O3
//TEST:SIMPLE(filecheck=PTX): -target ptx -entry main -stage compute
// PTX: .visible .entry main_0

// On CUDA, shader parameters are flattened into a `ConstantBuffer<GlobalParams>` global param,
// and a buffer handle is loaded from one of its fields. An element pointer derived from that
// handle addresses the buffer contents, so it must not inherit the ConstantBuffer aliasing
// semantics of the parameter block that stores the handle. Otherwise alias analysis reports
// that a store to the buffer cannot alias a load from the same buffer, and `simplifyForEmit`
// re-issues the load after the store.

RWStructuredBuffer<uint> heap;

// CUDA: uint x_0 = *
// CUDA: uint y_0 = *
// CUDA: int(2)]) = 5U;
// CUDA: int(0)]) = y_0;
// CUDA: int(1)]) = x_0 + y_0;
// CUDA: if(x_0 == 3U)
// CUDA: uint z_0 = *
// CUDA: int(4)]) = *
// CUDA: int(6)]) = z_0;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    uint x = heap[0];
    uint y = heap[1];
    heap[2] = 5u;
    heap[0] = y;
    heap[1] = x + y;
    if (x == 3u)
        heap[3] = 7u;
    uint z = heap[4];
    heap[4] = heap[5];
    heap[6] = z;
}
