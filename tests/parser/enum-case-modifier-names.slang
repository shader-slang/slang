//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry useFormats -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=REJECTED,non-exhaustive):-target spirv -entry useFormats -stage compute

enum Format
{
    unorm = 0,
    snorm = 1,
    no_diff
}

enum RestrictedFormat
{
    [require(hlsl)] unorm = 3
}

RWStructuredBuffer<int> outputBuffer;

// HLSL: void useFormats(
[numthreads(1, 1, 1)]
void useFormats()
//REJECTED: entrypoint 'useFormats' uses features that are not available
{
    outputBuffer[0] = int(Format.unorm) + int(Format.snorm) + int(Format.no_diff);
    // RestrictedFormat.unorm requires HLSL, so the SPIR-V run reports an error.
    outputBuffer[1] = int(RestrictedFormat.unorm);
}
