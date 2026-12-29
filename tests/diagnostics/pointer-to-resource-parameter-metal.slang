// A pointer can only point to data in memory, and a parameter that holds a pointer to data with a
// texture is an error. On Metal the compiler reports the pointer when it generates code, because
// the layout of a parameter does not tell a texture from a `DescriptorHandle` there.

//TEST:SIMPLE(diag=CHECK): -target metal -entry computeMain -stage compute

struct WithTexture
{
    Texture2D texture;
    float4 value;
}

struct WithHandle
{
    DescriptorHandle<Texture2D> texture;
    float4 value;
}

uniform WithTexture* gData;

// A pointer to data with a `DescriptorHandle`, which is the type for a resource that is stored in
// memory, is fine.
uniform WithHandle* gHandle;

RWStructuredBuffer<float4> output;

[numthreads(1, 1, 1)]
void computeMain()
{
    output[0] = gData.value + gHandle.texture.Load(int3(0, 0, 0)) + gHandle.value;
//CHECK:              ^^^^^ error E38208
//CHECK:              ^^^^^ a pointer cannot point to 'WithTexture' on target 'metal'
}
