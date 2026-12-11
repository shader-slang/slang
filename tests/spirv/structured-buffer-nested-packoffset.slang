//TEST:SIMPLE(filecheck=CHECK): -entry main -target spirv-asm
// The inner fields occupy 48 bytes. The existing structured-buffer ABI reserves 64
// bytes for Inner, so changing the debug description must preserve the tail and stride.
// CHECK-DAG: OpMemberDecorate %Outer_std430 1 Offset 64
// CHECK-DAG: OpDecorate %_runtimearr_Outer_std430 ArrayStride 80
struct Inner
{
    float a : packoffset(c0.x);
    float4 b : packoffset(c1);
    float c : packoffset(c0.y);
    float4 d : packoffset(c2);
};
struct Outer { Inner value; float tail; };
StructuredBuffer<Outer> input;
RWStructuredBuffer<float> output;
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    Outer v = input[id.x];
    output[id.x] = v.tail + v.value.a + v.value.b.x + v.value.c + v.value.d.x;
}
