//TEST:SIMPLE(filecheck=METAL): -target metal -entry scalarMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry intMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry vector2Main -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry vector3Main -stage compute

// On Metal, SV_GroupIndex maps to [[thread_index_in_threadgroup]], so a narrower SV_GroupThreadID
// declared after it is never subscripted (`gtid_1[int(2)]` on a `uint`, which Metal rejects).

RWStructuredBuffer<uint> dst;

// METAL-DAG: uint {{[A-Za-z0-9_]+}} {{\[\[}}thread_index_in_threadgroup{{\]\]}}
// METAL-DAG: uint3 {{[A-Za-z0-9_]+}} {{\[\[}}thread_position_in_threadgroup{{\]\]}}
// METAL-NOT: {{\[}}int(2)]

[numthreads(2, 2, 1)]
void scalarMain(uint gi: SV_GroupIndex, uint gtid: SV_GroupThreadID)
{
    dst[gi] = gtid;
}

[numthreads(2, 2, 1)]
void intMain(uint gi: SV_GroupIndex, int gtid: SV_GroupThreadID)
{
    dst[gi] = uint(gtid);
}

[numthreads(2, 2, 1)]
void vector2Main(uint gi: SV_GroupIndex, uint2 gtid: SV_GroupThreadID)
{
    dst[gi] = gtid.x + gtid.y;
}

[numthreads(2, 2, 1)]
void vector3Main(uint3 gtid: SV_GroupThreadID, uint gi: SV_GroupIndex)
{
    dst[gi] = gtid.x + gtid.y;
}
