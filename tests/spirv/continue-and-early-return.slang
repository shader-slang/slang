//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -O1 -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -O2 -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -O1 -DFORCE_INLINE -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -O2 -DFORCE_INLINE -validate-with-downstream-compiler

// The loop's continue and the inlined helper's return should both use selections.
// CHECK-NOT: OpSwitch
// CHECK: OpLoopMerge
// CHECK-NOT: OpSwitch
// CHECK: OpBranchConditional
// CHECK-NOT: OpSwitch
// CHECK-NOT: OpFunctionCall
// CHECK: OpFunctionEnd
// CHECK-NOT: OpSwitch

RWStructuredBuffer<float> output;

#if defined(FORCE_INLINE)
[ForceInline]
#endif
float shade(float x)
{
    if (x < 0.0)
        return 0.0;
    return sqrt(x);
}

[shader("compute")]
[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    float sum = 0.0;
    for (int i = 0; i < 8; i++)
    {
        if (output[i] > 100.0)
            continue;
        sum += shade(output[id.x + i]);
    }
    output[id.x] = sum;
}
