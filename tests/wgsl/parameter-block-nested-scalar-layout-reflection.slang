//TEST:REFLECTION(filecheck=CHECK):-target wgsl -stage compute -entry computeMain -no-codegen
//TEST:REFLECTION(filecheck=CHECK):-target wgsl -stage compute -entry computeMain -no-codegen -force-glsl-scalar-layout

// The uniform data of a ParameterBlock nested in another is a `var<uniform>` on WGSL, which is
// std140: it gives `Nested` alignment 16 and rounds its size up to 16 bytes. Reflection must report
// that size with the forced scalar layout too, or a host sizing the binding from reflection
// (minBindingSize) disagrees with the shader. A nested ConstantBuffer is the same. A
// StructuredBuffer in the outer block is std430, as at global scope. A combined texture-sampler in
// the block takes two slots (texture and sampler), as it does at global scope and in a
// ConstantBuffer.

// S packs differently under scalar (20 bytes) and std430 (32 bytes).
struct S
{
    float3 v;
    float x;
    float y;
};

// Nested is the element of the parameter groups nested in Outer.
struct Nested
{
    float aa;
    int bb;
    RWStructuredBuffer<float> nc;
};

// Outer is the element of the parent ParameterBlock.
struct Outer
{
    float a;
    uint b;
    ParameterBlock<Nested> nested;
    ConstantBuffer<Nested> nestedCB;
    StructuredBuffer<S> sb;
    Sampler2D ts;
};

ParameterBlock<Outer> outer;
RWStructuredBuffer<float> output;

// CHECK: "name": "nested"
// CHECK: "name": "Nested"
// CHECK: "name": "nc"
// CHECK: "binding": {"kind": "descriptorTableSlot", "index": 1}
// CHECK-NEXT: }
// CHECK-NEXT: ],
// CHECK-NEXT: "sizes": [
// CHECK-NEXT: {"kind": "descriptorTableSlot", "value": 1},
// CHECK-NEXT: {"kind": "uniform", "value": 16, "alignment": 16}

// CHECK: "name": "nestedCB"
// CHECK: "name": "nc"
// CHECK: "binding": {"kind": "descriptorTableSlot", "index": 1}
// CHECK-NEXT: }
// CHECK-NEXT: ],
// CHECK-NEXT: "sizes": [
// CHECK-NEXT: {"kind": "descriptorTableSlot", "value": 1},
// CHECK-NEXT: {"kind": "uniform", "value": 16, "alignment": 16}

// CHECK: "name": "sb"
// CHECK: "name": "y"
// CHECK: "binding": {"kind": "uniform", "offset": 16, "size": 4, "elementStride": 0}
// CHECK-NEXT: }
// CHECK-NEXT: ],
// CHECK-NEXT: "sizes": [
// CHECK-NEXT: {"kind": "uniform", "value": 32, "alignment": 16}

// CHECK: "name": "ts"
// CHECK: "baseShape": "texture2D"
// CHECK: "sizes": [
// CHECK-NEXT: {"kind": "descriptorTableSlot", "value": 2}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    output[0] = outer.a + outer.b + outer.nested.aa + outer.nested.bb + outer.nested.nc[0] +
                outer.nestedCB.aa + outer.nestedCB.bb + outer.sb[1].y +
                outer.ts.SampleLevel(float2(0.5), 0).x;
}
