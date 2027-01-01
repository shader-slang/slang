// A byte-address buffer passed through a conversion to the unsized type is used,
// with -preserve-params: byte-address legalization replaces the accesses through
// equivalent structured-buffer parameters and must also remove the orphaned
// original conversions, so the replaced parameters are deallocated rather than
// surviving beside their same-binding clones. The array case composes the two
// view kinds: a conversion applied to an element of an array of buffers.

//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -preserve-params -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -preserve-params -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry computeMain -stage compute

ByteAddressBuffer sizedBuffer;
RWByteAddressBuffer writableSizedBuffer;
ByteAddressBuffer sizedArray[2];
RWStructuredBuffer<uint> outputBuffer;

uint readWord(__UnsizedByteAddressBuffer buffer, uint offset)
{
    return buffer.Load(offset);
}

void writeWord(__UnsizedRWByteAddressBuffer buffer, uint offset, uint value)
{
    buffer.Store(offset, value);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = readWord(sizedBuffer, 4);
    writeWord(writableSizedBuffer, 4, 7);
    outputBuffer[1] = readWord(sizedArray[1], 4);
}

// The equivalent structured-buffer parameter is created before the original, so it
// takes the `_0` name suffix. A leftover byte-address buffer would be a second
// declaration that also carries the buffer's name, with a higher suffix. The
// checks therefore allow only the `_0` declaration of each buffer, in any order.

// SPIRV: OpEntryPoint GLCompute
// SPIRV: OpName %sizedBuffer "sizedBuffer"
// SPIRV-NOT: "sizedBuffer_{{[0-9]+}}"
// SPIRV: %sizedBuffer = OpVariable
// SPIRV-NOT: %sizedBuffer_{{[0-9]+}} = OpVariable
// SPIRV: %writableSizedBuffer = OpVariable
// SPIRV-NOT: %writableSizedBuffer_{{[0-9]+}} = OpVariable
// SPIRV: %sizedArray = OpVariable
// SPIRV-NOT: %sizedArray_{{[0-9]+}} = OpVariable

// GLSL-NOT: } sizedBuffer_{{[1-9][0-9]*}};
// GLSL-NOT: } writableSizedBuffer_{{[1-9][0-9]*}};
// GLSL-NOT: } sizedArray_{{[1-9][0-9]*}}[2];
// GLSL: } sizedBuffer_0;
// GLSL-NOT: } sizedBuffer_{{[0-9]+}};
// GLSL: } writableSizedBuffer_0;
// GLSL-NOT: } writableSizedBuffer_{{[0-9]+}};
// GLSL: } sizedArray_0[2];
// GLSL-NOT: } sizedBuffer_{{[0-9]+}};
// GLSL-NOT: } writableSizedBuffer_{{[0-9]+}};
// GLSL-NOT: } sizedArray_{{[0-9]+}}[2];
