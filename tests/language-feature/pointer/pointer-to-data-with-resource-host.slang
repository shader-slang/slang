// On a target that generates host code, a texture is data in memory like any other, so a pointer
// can point to data that holds one, wherever the pointer is: in a parameter, in a constant
// buffer, in a local variable, and in the parameter of a function. The rule that rejects such a
// pointer on a target like SPIR-V does not apply here.

//TEST:SIMPLE(filecheck=CPP): -target cpp -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=LLVM): -target llvm-shader-ir -entry computeValues -stage compute

struct WithTexture
{
    Texture2D texture;
    float4 value;
}

// A struct that holds the pointer as a field, for the constant buffer.
struct Globals
{
    WithTexture* data;
    float4 scale;
}

uniform WithTexture* gData;
ConstantBuffer<Globals> gConstants;
StructuredBuffer<uint64_t> gAddresses;
RWStructuredBuffer<float4> output;

[noinline]
float4 read(WithTexture* data)
{
    return data.texture.Load(int3(0, 0, 0)) + data.value;
}

[noinline]
float4 readValue(WithTexture* data)
{
    return data.value;
}

// CPP: read{{[A-Za-z0-9_]*}}(WithTexture{{[A-Za-z0-9_]*}}{{ *}}* data
// CPP: computeMain

// CUDA: read{{[A-Za-z0-9_]*}}(WithTexture{{[A-Za-z0-9_]*}}{{ *}}* data
// CUDA: computeMain

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uniform WithTexture* data)
{
    WithTexture* local = (WithTexture*)gAddresses[0];
    output[0] = read(gData) + read(data) + read(local) + read(gConstants.data) * gConstants.scale;
}

// The LLVM target has no operations on a texture, so this entry point only reads the data next
// to it.

// LLVM: define {{.*}}readValue
// LLVM: define {{.*}}computeValues

[shader("compute")]
[numthreads(1, 1, 1)]
void computeValues(uniform WithTexture* data)
{
    WithTexture* local = (WithTexture*)gAddresses[0];
    output[0] = readValue(gData) + readValue(data) + readValue(local) +
                readValue(gConstants.data) * gConstants.scale;
}
