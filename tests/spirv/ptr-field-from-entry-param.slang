//TEST:SIMPLE(filecheck=COMPUTE): -target spirv -entry compute_main -stage compute
//TEST:SIMPLE(filecheck=FRAGMENT): -target spirv -entry fragment_main -stage fragment

// Regression test for the second reported shape of #13948. There is no local
// copy of a struct: the pointer is a field of the entry point's uniform
// parameter struct, extracted with FieldExtract and passed to a function that
// indexes an array in the pointee. The pointee needs a storage layout type (the
// array field), so the call is specialized to take the storage-typed pointer.
// Both stages asserted in `emitFieldAddress` before the fix.
//
// The SIMPLE lines need no GPU: they fail if the pass asserts, or, with
// SLANG_RUN_SPIRV_VALIDATION=1, if the SPIR-V is invalid.

// COMPUTE: OpEntryPoint GLCompute
// FRAGMENT: OpEntryPoint Fragment

struct Map
{
    float4 levels[4];
}

struct Push
{
    Map* map;
    float4* output;
    uint k;
}

float4 level(Map* map, uint k)
{
    return map->levels[k];
}

[shader("compute")]
[numthreads(1, 1, 1)]
void compute_main(uint3 id : SV_DispatchThreadID, uniform Push push)
{
    push.output[0] = level(push.map, id.x);
}

[shader("fragment")]
float4 fragment_main(uniform Push push) : SV_Target
{
    return level(push.map, push.k);
}
