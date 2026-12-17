//TEST:SIMPLE(filecheck=CHECK): -entry main -target spirv-asm
// Inner ends at byte 48 even though its third field fills an earlier gap.
// CHECK-DAG: OpMemberDecorate %Outer_std430 1 Offset 48
// CHECK-DAG: OpDecorate %_runtimearr_Outer_std430 ArrayStride 64
struct Inner
{
    float a : packoffset(c0.x);
    float4 b : packoffset(c1);
    float c : packoffset(c0.y);
    float4 d : packoffset(c2);
};

// The offset of tail checks the size of Inner. Using Outer as the buffer element
// also checks that its stride includes the padding after tail.
struct Outer
{
    Inner value;
    float tail;
};

StructuredBuffer<Outer> input;
RWStructuredBuffer<float> output;
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    Outer v = input[id.x];
    output[id.x] = v.tail + v.value.a + v.value.b.x + v.value.c + v.value.d.x;
}
