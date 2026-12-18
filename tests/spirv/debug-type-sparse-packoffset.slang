// Check that a gap introduced by packoffset is included in the debug sizes of a
// nested member and its enclosing struct, the array stride and the next field's offset.

//TEST:SIMPLE(filecheck=CHECK): -entry main -stage compute -target spirv-asm -O0 -g2

// Placing x at byte 52 leaves a gap at the start of Inner.
struct Inner { float x : packoffset(c3.y); };

// Outer inherits the full 64-byte std140 size of its only member.
struct Outer { Inner value; };

// The offset of tail shows how much space both array elements occupy.
struct Block { Outer elements[2]; float tail; };
ConstantBuffer<Block> input;
RWStructuredBuffer<float> result;

[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    result[id.x] = input.elements[id.x & 1].value.x + input.tail;
}

// CHECK-DAG: OpMemberDecorate %Inner_std140 0 Offset 52
// CHECK-DAG: OpDecorate %{{[^ ]+}} ArrayStride 64
// CHECK-DAG: OpMemberDecorate %Block_std140 1 Offset 128
// CHECK-DAG: [[VALUE:%[0-9]+]] = OpString "value"
// CHECK-DAG: [[OUTER:%[0-9]+]] = OpString "Outer_std140"
// CHECK-DAG: [[MEMBER:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[VALUE]] {{.*}} %uint_0 %uint_512 %uint_0
// CHECK-DAG: DebugTypeComposite [[OUTER]] {{.*}} %uint_512 %uint_131072 [[MEMBER]]
