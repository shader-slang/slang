// Assign whole structs so SSA merges both the ordinary fields and the texture extracted
// from the constant buffer. Two distinct bindings keep the merge from folding away.

//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry undefinedIncoming -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107
//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry undefinedIncoming -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107 -O0
//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry undefinedIncoming -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107 -minimum-slang-optimization
//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry definedIncoming -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107
//TEST:SIMPLE(filecheck=DEFAULT): -target spirv -entry defaultWeight -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107
//TEST:SIMPLE(filecheck=DEFAULT): -target spirv -entry defaultWeight -stage compute -validate-ir -Wno-41035 -Wno-31106 -Wno-31107 -O0

// CHECK-DAG: OpAccessChain {{.*}} %first %int_0
// CHECK-DAG: OpAccessChain {{.*}} %second %int_0
// CHECK-DAG: OpLoad {{.*}} %first_texture
// CHECK-DAG: OpLoad {{.*}} %second_texture
// CHECK: OpImageFetch
// CHECK: OpFAdd
// CHECK: OpFAdd
// CHECK: OpStore

// Resource splitting moves texture out of the constant buffer and leaves value inside.
struct Data
{
    Texture2D<float4> texture;
    float4 value;
};

// Each branch must pass the buffer, its extracted texture and weight in the same order.
struct Args
{
    ConstantBuffer<Data> constants;
    float4 weight;
};

ConstantBuffer<Data> first;
ConstantBuffer<Data> second;
RWStructuredBuffer<float4> output;
cbuffer Settings { uint mode; };

// Modes 1 and 2 select different bindings. All other modes leave args uninitialized.
[numthreads(1, 1, 1)]
void undefinedIncoming()
{
    Args args;
    if (mode == 1)
        args = { first, float4(2) };
    else if (mode == 2)
        args = { second, float4(3) };
    output[0] = args.constants.value + args.constants.texture.Load(int3(0)) + args.weight;
}

// The same merge must also work when every path supplies a binding.
[numthreads(1, 1, 1)]
void definedIncoming()
{
    Args args = { first, float4(2) };
    if (mode != 0)
        args = { second, float4(3) };
    output[0] = args.constants.value + args.constants.texture.Load(int3(0)) + args.weight;
}

// Default construction keeps a void placeholder for the resource field. Reading the
// following ordinary field must still produce its default value.
// DEFAULT: %[[ZERO:[A-Za-z0-9_]+]] = OpConstantComposite %v4float %float_0 %float_0 %float_0 %float_0
// DEFAULT: OpStore {{%[A-Za-z0-9_]+}} %[[ZERO]]
[numthreads(1, 1, 1)]
void defaultWeight()
{
    Args args = __default<Args>();
    output[0] = args.weight;
}
