//TEST:SIMPLE(filecheck=SPV): -target spirv-asm
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -profile sm_6_0
//TEST:SIMPLE(filecheck=SPV): -target spirv-asm -zero-initialize

// A 70,000-element array exceeds the SPIR-V instruction word count limit for
// OpConstantComposite. The implicit initializer must use OpConstantNull for the array.
struct Table
{
    uint entries[70000];
    uint count;
};

static Table table;
static uint explicitZeros[4096] = {};
static uint bias = 3;
// `asuint` makes the sign bit of `-0.0f` in the second row observable.
static float negativeZero[2][2] = { {}, { -0.0f, 0.0f } };
static groupshared uint sharedValue;

RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    // We read the neighbor of the element we wrote so we observe its initial value.
    uint i = tid.x % 70000;
    table.entries[i] = tid.y;
    explicitZeros[tid.x % 4096] = tid.y;
    sharedValue = tid.z;
    result[i] = table.entries[(i + 1) % 70000] + table.count + sharedValue +
                explicitZeros[(tid.x + 1) % 4096] + bias + asuint(negativeZero[1][0]);
}

// With or without `-zero-initialize`, the private table starts at zero. The first
// store to `sharedValue` comes from `tid.z`.
// SPV-DAG: OpConstantNull %_arr_uint_int_70000
// SPV-DAG: %sharedValue = OpVariable {{.*}} Workgroup{{$}}
// SPV-NOT: OpStore %sharedValue
// SPV: OpStore %table
// SPV-NOT: OpStore %sharedValue
// SPV: [[Z:%[0-9]+]] = OpCompositeExtract %uint {{%[0-9]+}} 2
// SPV-NOT: OpStore %sharedValue
// SPV: OpStore %sharedValue [[Z]]

// HLSL zero-initializes statics, so we can omit the initializers for `table` and
// `explicitZeros`. We still need the nonzero bias and the sign bit of `-0.0f`.
// HLSL-DAG: static Table{{.*}} table_{{[0-9]+}};
// HLSL-DAG: static uint{{ +}}explicitZeros_{{[0-9]+}}[4096L];
// HLSL-DAG: static uint bias_{{[0-9]+}} = 3U;
// HLSL-DAG: { -0.0f, 0.0f }
// HLSL-NOT: 0U, 0U
