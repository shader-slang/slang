// A pointer can point to data with a `DescriptorHandle`, which is the type for a resource that is
// stored in memory, wherever the pointer is: in a parameter, in a constant buffer, a parameter
// block or the element of a structured buffer, in a local variable, and in the parameter of a
// function. The rule that a pointer cannot point to data that holds a resource does not apply
// to such data.

//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute

struct WithHandle
{
    DescriptorHandle<Texture2D> texture;
    float4 value;
}

// A struct that holds the pointer as a field, for the constant buffer, the parameter block and
// the structured buffer.
struct Globals
{
    WithHandle* data;
    float4 scale;
}

uniform WithHandle* gData;
ConstantBuffer<Globals> gConstants;
ParameterBlock<Globals> gBlock;
StructuredBuffer<Globals> gElements;
StructuredBuffer<uint64_t> gAddresses;
RWStructuredBuffer<float4> output;

[noinline]
float4 read(WithHandle* data)
{
    return data.texture.Load(int3(0, 0, 0)) + data.value;
}

// SPIRV: OpTypePointer PhysicalStorageBuffer %WithHandle
// SPIRV: OpFunctionCall

// METAL: read{{[A-Za-z0-9_]*}}(WithHandle{{[A-Za-z0-9_]*}} device* data
// METAL: computeMain

[numthreads(1, 1, 1)]
void computeMain(uniform WithHandle* data)
{
    WithHandle* local = (WithHandle*)gAddresses[0];
    output[0] = read(gData) + read(data) + read(local) + read(gConstants.data) * gConstants.scale +
                read(gBlock.data) + read(gElements[0].data);
}
