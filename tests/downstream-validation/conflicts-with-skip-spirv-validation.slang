// `-validate-with-downstream-compiler` asks for validation and `-skip-spirv-validation` skips it.
// `slangc` rejects the pair during command-line processing, in either order, with exit code 1.

//TEST:SIMPLE(filecheck=CHECK,exit-code=1): -target spirv-asm -entry computeMain -stage compute -validate-with-downstream-compiler -skip-spirv-validation
//TEST:SIMPLE(filecheck=CHECK,exit-code=1): -target spirv-asm -entry computeMain -stage compute -skip-spirv-validation -validate-with-downstream-compiler

// CHECK: error[E00136]
// CHECK: '-validate-with-downstream-compiler' cannot be combined with '-skip-spirv-validation'

RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = 1.0;
}
