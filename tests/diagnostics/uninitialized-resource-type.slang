// The TEST_2 HLSL checks omit downstream validation because FXC rejects a read of
// an uninitialized resource array, including the equivalent plain-local spelling.
//TEST:SIMPLE(diag=CHECK1): -target hlsl -DTEST_1
//TEST:SIMPLE(diag=CHECK2,exit-code=0,no-downstream-validation): -target hlsl -DTEST_2
//TEST:SIMPLE(filecheck=HLSL2,no-downstream-validation): -target hlsl -DTEST_2 -entry cs_main -stage compute

// TEST_1 rejects an initializer list for a resource field. In TEST_2, process
// samples bar[0] only when foo.sample_bar is true. Passing the unwritten struct
// should produce just the uninitialized-variable warning. Check that HLSL reads
// the same uninitialized array it would emit for a plain local.

// HLSL2: Texture2D<float4 > [[BAR:[A-Za-z0-9_]+]][2L];
// HLSL2: [[BAR]][int(0)].Sample(

SamplerState sampler;

struct Foo
{
    bool sample_bar = false;
#ifdef TEST_1
    Texture2D<float4> bar = {};
//CHECK1:                   ^ cannot use initializer list
#elif defined(TEST_2)
    Texture2D<float4> bar[2];
#endif
};

struct Result
{
    float4 color = float4(0.0);
};

Result process(in Foo foo)
{
    Result result = {};

    if (foo.sample_bar) {
#ifdef TEST_1
        result.color = foo.bar.Sample(sampler, float2(0.0, 0.0));
#elif defined(TEST_2)
        result.color = foo.bar[0].Sample(sampler, float2(0.0, 0.0));
#endif
    }

    return result;
}

[shader("compute")]
[numthreads(8, 8, 1)]
float4 cs_main(uint3 thread_id : SV_DispatchThreadID) {
    Foo foo;
    const let result = process(foo);
//CHECK2:                     ^ use of uninitialized variable
//CHECK2:                     ^ use of uninitialized variable 'foo'
    return result.color;
}
