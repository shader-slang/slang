// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X8000: Invalid Bytecode: Invalid operand type for operand #3 of opcode #20
//TEST:SIMPLE(filecheck=HLSL,no-downstream-validation):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK,non-exhaustive):-target spirv -entry computeMain -stage compute

// The result of a function that `throws` has a field for the value and a field for the error.
// The path that throws fills the value field with a default value, and the path that returns
// fills the error field with one. HLSL source can leave a local texture uninitialized, so
// `pick` and `indexOf` compile for HLSL. A texture has no default value on SPIR-V, so that
// target reports the `throw` in `pick` and the `return` in `indexOf`.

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

int indexOf(int index) throws Texture2D<float4>
{
    if (index < 0)
        throw gTexture;
    return index;
/*CHECK:
    ^^^^^^ opaque type in local variable is not supported for Khronos targets
*/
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

    do
    {
        let index = try indexOf(int(dispatchThreadID.x) - 1);
        outputBuffer[1] = float4(index);
    }
    catch (fallback : Texture2D<float4>)
    {
        // HLSL: SampleLevel
        outputBuffer[1] = fallback.SampleLevel(gSampler, float2(0.5), 0);
    }
}
