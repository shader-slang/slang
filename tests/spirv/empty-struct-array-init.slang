//TEST:SIMPLE: -target spirv -O0 -o empty-struct-array-init.spv

struct Empty
{
}

static Empty emptyTable[4] = {};
RWStructuredBuffer<uint> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    emptyTable[tid.x % 4] = {};
    result[tid.x] = tid.y;
}
