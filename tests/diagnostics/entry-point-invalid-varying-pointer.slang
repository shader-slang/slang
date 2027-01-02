// A pointer can be a varying parameter only when everything that can be reached through it is data
// in memory. A texture, a sampler or a buffer is not: type legalization takes such an object out of
// the pointed-to data to pass it along with the pointer, and a varying parameter cannot hold it.

//TEST:SIMPLE(diag=STRUCT): -target spirv -entry fragmentStruct -stage fragment
//TEST:SIMPLE(diag=DIRECT): -target spirv -entry fragmentDirect -stage fragment
//TEST:SIMPLE(diag=NESTED): -target spirv -entry fragmentNested -stage fragment
//TEST:SIMPLE(diag=CYCLE): -target spirv -entry fragmentCycle -stage fragment
//TEST:SIMPLE(diag=BUFFER): -target spirv -entry fragmentBuffer -stage fragment
//TEST:SIMPLE(diag=OUTPUT): -target spirv -entry vertexOutput -stage vertex

struct WithTexture
{
    Texture2D texture;
    float4 value;
}

// The struct that the pointer points to has a texture.
struct StructInput
{
    WithTexture* data : DATA;
//STRUCT:        ^^^^ not a valid varying parameter
//STRUCT:        ^^^^ parameter 'data' is not a valid varying parameter.
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentStruct(StructInput input) : SV_Target
{
    return input.data.value * input.weight;
}

// The pointer points straight to a texture.
struct DirectInput
{
    Texture2D* texture : TEX;
//DIRECT:      ^^^^^^^ not a valid varying parameter
//DIRECT:      ^^^^^^^ parameter 'texture' is not a valid varying parameter.
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentDirect(DirectInput input) : SV_Target
{
    return float4(input.weight);
}

// The texture is behind a second pointer, in an array.
struct Middle
{
    WithTexture* links[2];
    float4 value;
}

struct NestedInput
{
    Middle* data : DATA;
//NESTED:   ^^^^ not a valid varying parameter
//NESTED:   ^^^^ parameter 'data' is not a valid varying parameter.
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentNested(NestedInput input) : SV_Target
{
    return input.data.value * input.weight;
}

// The struct that the pointer points to has a sampler, and points back to itself.
struct SamplerNode
{
    SamplerNode* next;
    SamplerState sampler;
    float4 value;
}

struct CycleInput
{
    SamplerNode* node : NODE;
//CYCLE:         ^^^^ not a valid varying parameter
//CYCLE:         ^^^^ parameter 'node' is not a valid varying parameter.
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentCycle(CycleInput input) : SV_Target
{
    return input.node.value * input.weight;
}

// The struct that the pointer points to has a buffer.
struct WithBuffer
{
    StructuredBuffer<float4> values;
    float4 value;
}

struct BufferInput
{
    WithBuffer* data : DATA;
//BUFFER:       ^^^^ not a valid varying parameter
//BUFFER:       ^^^^ parameter 'data' is not a valid varying parameter.
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentBuffer(BufferInput input) : SV_Target
{
    return input.data.value * input.weight;
}

// The pointer is a varying output.
struct VertexOutput
{
    float4 position : SV_Position;
    Texture2D* texture : TEX;
//OUTPUT:      ^^^^^^^ not a valid varying parameter
//OUTPUT:      ^^^^^^^ parameter 'texture' is not a valid varying parameter.
}

[shader("vertex")]
VertexOutput vertexOutput(float4 position : POSITION, uniform uint64_t address)
{
    VertexOutput output;
    output.position = position;
    output.texture = (Texture2D*)address;
    return output;
}
