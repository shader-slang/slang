// A struct containing an interface-typed field used as an entry point
// parameter should generate dynamic dispatch code when conformances
// are registered.
//
// SPIRV and WGSL targets hit a separate assertion in storage-to-logical
// type legalization and are left disabled until that is resolved.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3017: cannot convert from 'struct Tuple_0' to 'struct Tuple_1'
//TEST:SIMPLE(filecheck=HLSL,no-downstream-validation): -target hlsl -stage compute -entry computeMain -conformance "ImplA:IFoo=0" -conformance "ImplB:IFoo=1"
// TODO(#14152): Remove `no-downstream-validation` when #14152 is fixed.
// The GLSL output has the same problem as the Metal output: it passes a `Tuple_1` where the callee takes a `Tuple_0`.
//TEST:SIMPLE(filecheck=GLSL,no-downstream-validation): -target glsl -stage compute -entry computeMain -conformance "ImplA:IFoo=0" -conformance "ImplB:IFoo=1"
//DISABLE_TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -stage compute -entry computeMain -conformance "ImplA:IFoo=0" -conformance "ImplB:IFoo=1"
// TODO(#14152): Remove `no-downstream-validation` when #14152 is fixed.
// The Metal output passes a `Tuple_1` where the callee takes a `Tuple_0` (two existential layouts).
//TEST:SIMPLE(filecheck=MTL,no-downstream-validation): -target metal -stage compute -entry computeMain -conformance "ImplA:IFoo=0" -conformance "ImplB:IFoo=1"
//DISABLE_TEST:SIMPLE(filecheck=WGSL): -target wgsl -stage compute -entry computeMain -conformance "ImplA:IFoo=0" -conformance "ImplB:IFoo=1"

[anyValueSize(16)]
interface IFoo
{
    float getValue();
}

struct ImplA : IFoo
{
    float v;
    float getValue() { return v; }
}

struct ImplB : IFoo
{
    float v;
    float getValue() { return v * 2.0; }
}

struct Params
{
    IFoo foo;
    float scale;
}

RWStructuredBuffer<float> outputBuffer;

void takeRef(inout IFoo f, RWStructuredBuffer<float> buf)
{
    buf[1] = f.getValue();
}

// HLSL: void computeMain
// HLSL: switch
// The two calls below are matched order-independently (not sequentially):
// the switch-case order between ImplA and ImplB is not guaranteed across
// compilers/platforms (confirmed -- MSVC and GCC emit them in opposite
// orders).
// HLSL-DAG: ImplA_getValue
// HLSL-DAG: ImplB_getValue
// GLSL: void main()
// MTL: void computeMain
[numthreads(1, 1, 1)]
void computeMain(uniform Params p)
{
    outputBuffer[0] = p.foo.getValue() * p.scale;
    takeRef(p.foo, outputBuffer);
}
