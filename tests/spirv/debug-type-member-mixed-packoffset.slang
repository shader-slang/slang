//TEST:SIMPLE(filecheck=CHECK): -entry main -stage compute -target spirv-asm -O0 -g2
//TEST:REFLECTION(filecheck=REFLECT): -entry main -stage compute -target spirv -no-codegen
//
// A packoffset places one field beyond the implicit fields. Check that the debugger
// sees the offsets of the emitted members, including the implicit field after it.
cbuffer Mixed
{
    float implicitFirst;
    float placed : packoffset(c3.y);
    float implicitLast;
};

RWStructuredBuffer<float> result;

[numthreads(1, 1, 1)]
void main()
{
    result[0] = implicitFirst + placed + implicitLast;
}

// CHECK-DAG: [[FIRST:%[0-9]+]] = OpString "implicitFirst"
// CHECK-DAG: [[PLACED:%[0-9]+]] = OpString "placed"
// CHECK-DAG: [[LAST:%[0-9]+]] = OpString "implicitLast"
// CHECK-DAG: {{^}}OpMemberDecorate %SLANG_ParameterGroup_Mixed_std140 0 Offset 56{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %SLANG_ParameterGroup_Mixed_std140 1 Offset 52{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %SLANG_ParameterGroup_Mixed_std140 2 Offset 60{{$}}
// CHECK-DAG: [[M0:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[FIRST]] {{.*}} %uint_448 %uint_32 %uint_0
// CHECK-DAG: [[M1:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[PLACED]] {{.*}} %uint_416 %uint_32 %uint_0
// CHECK-DAG: [[M2:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[LAST]] {{.*}} %uint_480 %uint_32 %uint_0
// CHECK-DAG: DebugTypeComposite {{.*}} %uint_512 %uint_131072 [[M0]] [[M1]] [[M2]]{{$}}

// Reflection places explicitly packed fields first. Match the SPIR-V checks above by field name.
// REFLECT: "name": "placed"
// REFLECT: "offset": 52
// REFLECT: "name": "implicitFirst"
// REFLECT: "offset": 56
// REFLECT: "name": "implicitLast"
// REFLECT: "offset": 60
