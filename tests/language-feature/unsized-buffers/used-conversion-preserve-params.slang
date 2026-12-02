// A byte-address buffer passed through a conversion to the unsized type is used,
// with -preserve-params: byte-address legalization replaces the loads through an
// equivalent structured-buffer parameter and must also remove the orphaned original
// conversion, so the replaced parameter is deallocated rather than surviving beside
// its same-binding clone.

//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -preserve-params -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -preserve-params -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry computeMain -stage compute

ByteAddressBuffer sizedBuffer;
RWStructuredBuffer<uint> outputBuffer;

uint readWord(__UnsizedByteAddressBuffer buffer, uint offset)
{
    return buffer.Load(offset);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = readWord(sizedBuffer, 4);
}

// Compiling with -preserve-params must not abort in SPIR-V emission, and the
// byte-address buffer must be declared exactly once at binding 0: its
// structured-buffer replacement, not a second byte-address block.
// SPIRV: OpEntryPoint GLCompute
// GLSL: layout(std430, binding = 0) readonly buffer StructuredBuffer_uint_t_{{[0-9]+}} {
// GLSL-NOT: binding = 0
