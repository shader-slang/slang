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
// The first row repeats zero, but asuint observes the sign bit in the second row.
static float negativeZero[2][2] = { {}, { -0.0f, 0.0f } };
static groupshared uint sharedValue;

RWStructuredBuffer<uint> result;

[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    // Write one element and read its neighbor so the initial array contents matter.
    uint i = tid.x % 70000;
    table.entries[i] = tid.y;
    explicitZeros[tid.x % 4096] = tid.y;
    sharedValue = tid.z;
    result[i] = table.entries[(i + 1) % 70000] + table.count + sharedValue +
                explicitZeros[(tid.x + 1) % 4096] + bias + asuint(negativeZero[1][0]);
}

// With or without -zero-initialize, initialize the private table but leave
// groupshared storage alone. The first store to sharedValue must come from tid.z.
// SPV-DAG: OpConstantNull %_arr_uint_int_70000
// SPV-DAG: %sharedValue = OpVariable {{.*}} Workgroup{{$}}
// SPV-NOT: OpStore %sharedValue
// SPV: OpStore %table
// SPV-NOT: OpStore %sharedValue
// SPV: [[Z:%[0-9]+]] = OpCompositeExtract %uint {{%[0-9]+}} 2
// SPV-NOT: OpStore %sharedValue
// SPV: OpStore %sharedValue [[Z]]

// HLSL already zero-initializes statics. Omit both the implicit table initializer
// and the explicit empty list without dropping the bias or changing the sign of zero.
// HLSL-DAG: static Table{{.*}} table_{{[0-9]+}};
// HLSL-DAG: static uint{{ +}}explicitZeros_{{[0-9]+}}[4096L];
// HLSL-DAG: static uint bias_{{[0-9]+}} = 3U;
// HLSL-DAG: { -0.0f, 0.0f }
// HLSL-NOT: 0U, 0U
