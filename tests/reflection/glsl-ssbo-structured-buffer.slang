// Reflection of GLSL `buffer` blocks on targets that lower them to `RWStructuredBuffer`.
//
// On HLSL, `ArrayBlock` is emitted as `RWStructuredBuffer<uint>` and `StructBlock` as
// `RWStructuredBuffer<StructBlock>`, so reflection reports each block as a structured buffer with
// that element type. On SPIR-V the blocks stay storage buffers and keep their plain layout.

//TEST:REFLECTION(filecheck=HLSL):-stage compute -entry computeMain -target hlsl -lang glsl -no-codegen
//TEST:REFLECTION(filecheck=SPIRV):-stage compute -entry computeMain -target spirv -lang glsl -no-codegen

#version 450

layout(binding = 0) buffer ArrayBlock
{
    uint data[];
} arrayBlock;

layout(binding = 1) buffer StructBlock
{
    vec4 v;
    uint u;
} structBlock;

layout(local_size_x = 1) in;
void computeMain()
{
    arrayBlock.data[0] = structBlock.u;
}

// HLSL: "name": "arrayBlock",
// HLSL: "kind": "shaderStorageBuffer",
// HLSL-NEXT: "elementType": {
// HLSL-NEXT: "fullName": "uint",
// HLSL-NEXT: "kind": "scalar",
// HLSL-NEXT: "scalarType": "uint32",
// HLSL-NEXT: "sizes": [
// HLSL-NEXT: {"kind": "uniform", "value": 4, "alignment": 4}
// HLSL: "name": "structBlock",
// HLSL: "kind": "shaderStorageBuffer",
// HLSL-NEXT: "elementType": {
// HLSL-NEXT: "fullName": "SLANG_ParameterGroup_StructBlock",
// HLSL-NEXT: "kind": "struct",
// HLSL: "name": "u",
// HLSL: "binding": {"kind": "uniform", "offset": 16, "size": 4, "elementStride": 0}
// HLSL: {"kind": "uniform", "value": 20, "alignment": 4}

// SPIRV: "name": "arrayBlock",
// SPIRV: "kind": "shaderStorageBuffer",
// SPIRV-NEXT: "elementType": {
// SPIRV-NEXT: "kind": "None",
// SPIRV: "name": "structBlock",
// SPIRV: "kind": "shaderStorageBuffer",
// SPIRV-NEXT: "elementType": {
// SPIRV-NEXT: "kind": "None",
