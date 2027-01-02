// A pointer can only point to data in memory. A texture, a sampler or a buffer is not data in
// memory on a target such as SPIR-V: the compiler takes such a resource out of the data that
// holds it and binds it on its own, and it cannot do that for data behind a pointer. A parameter
// that holds a pointer to data with a resource is therefore an error, whether or not the code
// reads the resource, and wherever in the parameter the pointer is.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain -stage compute

// The data with a resource that most of the pointers below point to.
struct WithTexture
{
    Texture2D texture;
    float4 value;
}

// The pointer is a global parameter, and the code reads the texture.
uniform WithTexture* gUsed;
//CHECK:             ^^^^^ error E39034
//CHECK:             ^^^^^ parameter 'gUsed' holds a pointer to 'WithTexture', and the pointed-to data holds a resource

// The code never uses the pointer.
uniform WithTexture* gUnused;
//CHECK:             ^^^^^^^ error E39034
//CHECK:             ^^^^^^^ parameter 'gUnused' holds a pointer to

// The pointer is a field of a struct, in a constant buffer, in a parameter block that the code
// never uses, and in the element of a structured buffer.
struct Globals
{
    WithTexture* data;
    float4 scale;
}

ConstantBuffer<Globals> gConstants;
//CHECK:                ^^^^^^^^^^ error E39034
//CHECK:                ^^^^^^^^^^ parameter 'gConstants' holds a pointer to

ParameterBlock<Globals> gUnusedBlock;
//CHECK:                ^^^^^^^^^^^^ error E39034
//CHECK:                ^^^^^^^^^^^^ parameter 'gUnusedBlock' holds a pointer to

StructuredBuffer<Globals> gElements;
//CHECK:                  ^^^^^^^^^ error E39034
//CHECK:                  ^^^^^^^^^ parameter 'gElements' holds a pointer to

// The pointers are the elements of an array.
uniform WithTexture* gItems[2];
//CHECK:             ^^^^^^ error E39034
//CHECK:             ^^^^^^ parameter 'gItems' holds a pointer to

// The texture is behind a second pointer.
uniform WithTexture** gIndirect;
//CHECK:              ^^^^^^^^^ error E39034
//CHECK:              ^^^^^^^^^ parameter 'gIndirect' holds a pointer to

// The texture is behind a second pointer, which is in an array in the pointed-to struct.
struct Middle
{
    WithTexture* links[2];
    float4 value;
}

uniform Middle* gNested;
//CHECK:        ^^^^^^^ error E39034
//CHECK:        ^^^^^^^ parameter 'gNested' holds a pointer to

// The struct that the pointer points to has a sampler, and points back to itself.
struct SamplerNode
{
    SamplerNode* next;
    SamplerState sampler;
    float4 value;
}

uniform SamplerNode* gHead;
//CHECK:             ^^^^^ error E39034
//CHECK:             ^^^^^ parameter 'gHead' holds a pointer to

// The pointer points straight to a texture, to a buffer, and to a constant buffer.
uniform Texture2D* gTexture;
//CHECK:           ^^^^^^^^ error E39034
//CHECK:           ^^^^^^^^ parameter 'gTexture' holds a pointer to 'Texture2D<vector<float,4>>', and the pointed-to data holds a resource

uniform StructuredBuffer<float4>* gBuffer;
//CHECK:                          ^^^^^^^ error E39034
//CHECK:                          ^^^^^^^ parameter 'gBuffer' holds a pointer to

struct Constants
{
    float4 value;
}

uniform ConstantBuffer<Constants>* gConstantBuffer;
//CHECK:                           ^^^^^^^^^^^^^^^ error E39034
//CHECK:                           ^^^^^^^^^^^^^^^ parameter 'gConstantBuffer' holds a pointer to

// The type of the pointer is only known once a generic struct is specialized.
struct Holder<T>
{
    T* data;
    float4 scale;
}

ConstantBuffer<Holder<WithTexture>> gHolder;
//CHECK:                            ^^^^^^^ error E39034
//CHECK:                            ^^^^^^^ parameter 'gHolder' holds a pointer to

// A pointer to plain data is fine, and so is a pointer to data with a `DescriptorHandle`, which
// is the type for a resource that is stored in memory. A texture that is not behind a pointer is
// fine as well.
struct Plain
{
    float4 value;
}

struct WithHandle
{
    DescriptorHandle<Texture2D> texture;
    float4 value;
}

uniform Plain* gPlain;
uniform WithHandle* gHandle;
ConstantBuffer<Holder<Plain>> gPlainHolder;
uniform WithTexture gValue;

RWStructuredBuffer<float4> output;

// The pointer is a `uniform` parameter of the entry point.
[numthreads(1, 1, 1)]
void computeMain(uniform WithTexture* data)
//CHECK:                              ^^^^ error E39034
//CHECK:                              ^^^^ parameter 'data' holds a pointer to 'WithTexture', and the pointed-to data holds a resource
{
    output[0] = gUsed.texture.Load(int3(0, 0, 0)) + gConstants.data.value * gConstants.scale +
                gElements[0].data.value + gItems[1].value + (*gIndirect).value + gNested.value +
                gHead.value + (*gTexture).Load(int3(0, 0, 0)) + (*gBuffer)[0] +
                (*gConstantBuffer).value + gHolder.data.value + data.value + gPlain.value +
                gHandle.texture.Load(int3(0, 0, 0)) + gPlainHolder.data.value +
                gValue.texture.Load(int3(0, 0, 0));
}
