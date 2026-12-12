//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -validate-ir

// The binding and the local have the same array type. Only the binding needs array storage.
// SPIRV: %bound = OpVariable {{%[^ ]+}} UniformConstant
// SPIRV-DAG: OpAccessChain {{%[^ ]+}} %bound %int_0
// SPIRV-DAG: OpAccessChain {{%[^ ]+}} %bound %int_1

Texture2D<float> bound[2];
SamplerState s;
RWStructuredBuffer<float> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    Texture2D<float> local[2];
    local[0] = bound[0];
    local[1] = bound[1];
    output[id.x] = local[0].SampleLevel(s, 0, 0) - local[1].SampleLevel(s, 0, 0);
}
