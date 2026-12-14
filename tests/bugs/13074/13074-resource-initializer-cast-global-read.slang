// An address cast must not hide a read from mutable global storage. The initializer still depends
// on when `textureIndex` is read, so moving it into the entry point is unsupported.
//
// Use SPIR-V so taking the address is legal and the initializer reaches the IR check.
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute -validate-ir

Texture2D<float4> textures[2];
static uint textureIndex = 0;

static Texture2D<float4> cachedTexture = textures[*reinterpret<Ptr<uint>>(&textureIndex)];
//CHECK:                 ^^^^^^^^^^^^^ cannot prove that a mutable resource initializer can be moved safely
//CHECK:                 ^^^^^^^^^^^^^ Slang cannot prove that moving the initializer for the mutable resource variable 'cachedTexture' to each entry point preserves observable behavior. The initializer may fail to return normally, may have externally observable side effects, or may read preexisting mutable storage, resource contents, or non-resource data from an explicit parameter group; initialize the resource explicitly in an entry point instead

RWStructuredBuffer<float4> output;

[numthreads(1, 1, 1)]
void main()
{
    output[0] = cachedTexture.Load(int3(0, 0, 0));
}
