//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target spirv -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target metal -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target cuda -no-codegen -DTEST_CASE=0
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=1
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=2
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=3
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=4
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss -stage miss -target hlsl -no-codegen -DTEST_CASE=5
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -experimental-feature -entry Miss<ConstantBuffer<Material>> -stage miss -target hlsl -no-codegen -DTEST_CASE=6
//CHECK: error[E38094]

import slang.raytracing.portable;

struct Material
{
    uint index;
}

struct NestedRecord
{
    ConstantBuffer<Material> buffers[2];
}

struct TraceContext : rt::ITraceContext
{
    typealias AccelerationStructure = rt::AccelerationStructure;
    typealias Motion = rt::NoMotion;
}

typealias BufferAlias = StructuredBuffer<Material>;

#if TEST_CASE == 6
struct GenericContext<R> : rt::IPayloadContext
{
    typealias TraceContext = ::TraceContext;
    typealias Payload = uint;
    typealias Record = R;
}

struct Miss<R> : rt::IMissShader
{
    typealias Context = GenericContext<R>;
    static void invoke(in rt::MissInput<Context> input) {}
}
#else
struct TestContext : rt::IPayloadContext
{
    typealias TraceContext = ::TraceContext;
    typealias Payload = uint;
#if TEST_CASE == 0
    typealias Record = ConstantBuffer<Material>;
#elif TEST_CASE == 1
    typealias Record = Texture2D;
#elif TEST_CASE == 2
    typealias Record = SamplerState;
#elif TEST_CASE == 3
    typealias Record = RaytracingAccelerationStructure;
#elif TEST_CASE == 4
    typealias Record = BufferAlias;
#else
    typealias Record = NestedRecord;
#endif
}

struct Miss : rt::IMissShader
{
    typealias Context = ::TestContext;
    static void invoke(in rt::MissInput<Context> input) {}
}
#endif
