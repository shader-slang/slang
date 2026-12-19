// NVRTC finds the CCCL headers (`cuda/std`, `cub`, `thrust`). Since CUDA 13.0 they are in
// `<cuda>/include/cccl` rather than `<cuda>/include`, and NVRTC, unlike nvcc, doesn't search that
// directory unless it is passed with `-I`. CUDA headers such as `<cooperative_groups.h>` include
// CCCL headers, so a kernel that uses them must compile to PTX.

//TEST:SIMPLE(filecheck=PTX): -target ptx -entry computeMain -stage compute

// PTX: .entry computeMain

RWStructuredBuffer<uint> outputBuffer;

// A CCCL header, included directly.
uint isSameIntInt()
{
    __target_switch
    {
    case cuda:
        __requirePrelude("#include <cuda/std/type_traits>");
        __intrinsic_asm "(cuda::std::is_same<int, int>::value ? 1u : 0u)";
    }
}

// A CUDA header that includes CCCL headers.
void gridSync()
{
    __target_switch
    {
    case cuda:
        __requirePrelude("#include <cooperative_groups.h>");
        __intrinsic_asm "cooperative_groups::this_grid().sync()";
    }
}

[numthreads(64, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = isSameIntInt();
    gridSync();
}
