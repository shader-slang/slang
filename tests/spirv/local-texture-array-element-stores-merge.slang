//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -validate-ir
//TEST:SIMPLE(diag=MISSING,non-exhaustive): -target spirv -DOMIT_SECOND_WRITE

Texture2D<float> texA;
Texture2D<float> texB;
SamplerState s;
RWStructuredBuffer<float> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    // Only two elements of this large array need scalar variables. The high index must be
    // written on every path to the sample, even though the low index is always initialized.
    Texture2D<float> t[128];
//MISSING:           ^ opaque type in local variable is not supported for Khronos targets
    t[0] = texA;
    if ((id.x & 1) != 0)
        t[127] = texA;
#ifndef OMIT_SECOND_WRITE
    else
        t[127] = texB;
#endif
    output[id.x] = t[0].SampleLevel(s, 0, 0) - t[127].SampleLevel(s, 0, 0);
}

// The low-index sample is the left operand. The high-index result also depends on texB.
// SPIRV: [[SAMPLE:%[^ ]+]] = OpImageSampleExplicitLod
// SPIRV: [[LOW:%[^ ]+]] = OpCompositeExtract %float [[SAMPLE]] 0
// SPIRV: OpLoad {{%[^ ]+}} %texB
// SPIRV: OpFSub %float [[LOW]]
