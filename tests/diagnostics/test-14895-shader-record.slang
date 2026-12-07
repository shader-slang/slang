//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target hlsl -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -no-codegen -DTEST_CASE=1
//CHECK: error[E38094]

struct Material
{
    uint index;
}

struct NestedRecord
{
    Texture2D texture;
}

struct Payload
{
    float4 value;
}

[[vk::shader_record]]
#if TEST_CASE == 0
ConstantBuffer<ConstantBuffer<Material>> sbt;
#else
ConstantBuffer<NestedRecord> sbt;
#endif

[shader("miss")]
void main(inout Payload payload)
{
    payload.value = float4(0);
}
