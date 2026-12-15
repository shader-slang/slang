// An unread texture field must not turn the warning about the unwritten argument into an error.
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry main -stage compute

// Mix a texture with ordinary data; the texture must remain unread in this test.
struct SampleArgs
{
    Texture2D<float4> texture;
    float4 scale;
};

RWStructuredBuffer<float4> output;

float4 getScale(SampleArgs args)
{
    return args.scale;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    SampleArgs args;
    output[0] = getScale(args);
//CHECK:                ^ use of uninitialized variable
//CHECK:                ^ use of uninitialized variable 'args'
}
