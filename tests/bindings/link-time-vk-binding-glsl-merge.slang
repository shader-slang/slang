// GLSL binding and set qualifiers merge into one attribute. Processing set = 5
// after binding = 3 must preserve the earlier binding value.

//TEST:SIMPLE_EX(filecheck=CHECK): -lang glsl tests/bindings/link-time-vk-binding-glsl-merge.slang -stage fragment -entry fragmentMain -target spirv-asm

#version 450

layout(binding = 3, set = 5) buffer Output
{
    uint result[];
};

// CHECK: OpName %[[RESULT:[A-Za-z_][A-Za-z_0-9]*]] "Output"
// CHECK: OpDecorate %[[RESULT]] Binding 3
// CHECK: OpDecorate %[[RESULT]] DescriptorSet 5

void fragmentMain()
{
    result[0] = 1;
}
