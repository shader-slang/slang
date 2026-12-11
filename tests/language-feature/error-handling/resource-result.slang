//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK,non-exhaustive):-target spirv -entry computeMain -stage compute

// The result of a function that `throws` has a field for the value, and the path that throws
// fills that field with a default value. HLSL source can leave a local texture uninitialized,
// so `pick` compiles for HLSL. A texture has no default value on SPIR-V, so that target reports
// the `throw`.

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

enum PickError
{
    Negative,
}

Texture2D<float4> pick(int index) throws PickError
{
    if (index < 0)
        throw PickError.Negative;
//CHECK:^^^^^ opaque type in local variable is not supported for Khronos targets
    return gTexture;
}

// HLSL: void computeMain(
[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    do
    {
        let picked = try pick(int(dispatchThreadID.x) - 1);
        // HLSL: SampleLevel
        outputBuffer[0] = picked.SampleLevel(gSampler, float2(0.5), 0);
    }
    catch (error : PickError)
    {
        outputBuffer[0] = float4(1);
    }
}
