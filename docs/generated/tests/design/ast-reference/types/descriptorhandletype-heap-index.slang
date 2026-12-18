//META: generated=true
//META: model=claude-sonnet-5-5
//META: generated_at=2026-11-02T10:45:10+00:00
//META: source_commit=6815ed82d5e8c95b0e1258ca2eba0ca9c7825d86
//META: doc_ref=docs/generated/design/ast-reference/types.md#nodes
//META: doc_section_digest=76ee6e7723bb37a4f19d893a5f6a1b0f60d1fe8881e266ab68ab9b3946c62211
//META: purpose=A DescriptorHandleType `DescriptorHandle<T>` is a bindless handle that carries a heap index; the HLSL backend recovers the concrete resource by indexing the descriptor heap with it.
//META: intent=functional
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that a descriptor handle is not an ordinary resource binding
// but an index-carrying handle: the two handle fields live in a
// constant buffer and are used directly as a texture and a sampler.
// CHECK matches the heap subscripts in the emitted HLSL, which is where
// the stored index is turned back into a concrete resource.
//
// The other text-emit back-ends each realise the same handle in their
// own bindless form, so the fan-out pins what each one does with the
// stored index. GLSL and SPIR-V declare an unbounded descriptor array
// and subscript it with the handle's index before sampling; WGSL does
// the same with an `array<texture_2d<f32>>` heap; Metal has no
// descriptor-heap indirection, so the handle is realised directly as
// the resource member of an argument buffer and the sample is issued
// off that member.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3004: undeclared identifier 'ResourceDescriptorHeap'
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute
// TODO: Remove `no-downstream-validation` when Tint accepts the output.
// The output uses the type `binding_array`, which Tint does not know.
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry computeMain -stage compute

struct Stuff
{
    DescriptorHandle<Texture2D<float4> > tex;
    DescriptorHandle<SamplerState> samp;
}

ConstantBuffer<Stuff> cb;
RWStructuredBuffer<float4> outBuf;

//CHECK-DAG: ResourceDescriptorHeap[
//CHECK-DAG: SamplerDescriptorHeap[

//GLSL-DAG: uniform texture2D  _slang_resource_heap_{{[0-9]+}}[]
//GLSL-DAG: uniform sampler  _slang_resource_heap_{{[0-9]+}}[]
//GLSL: sampler2D(_slang_resource_heap_{{[0-9]+}}[cb_0.tex_0.x],_slang_resource_heap_{{[0-9]+}}[cb_0.samp_0.x])

//METAL-DAG: texture2d<float, access::sample> tex_0;
//METAL-DAG: sampler samp_0;
//METAL: (cb_{{[0-9]+}}->tex_0).sample((cb_{{[0-9]+}}->samp_0)

//SPIRV-DAG: OpCapability RuntimeDescriptorArray
//SPIRV-DAG: %_runtimearr_{{[0-9]+}} = OpTypeRuntimeArray %{{[0-9]+}}
//SPIRV-DAG: OpAccessChain %_ptr_UniformConstant_{{[0-9]+}} %__slang_resource_heap %{{[0-9]+}}
//SPIRV-DAG: OpAccessChain %_ptr_UniformConstant_{{[0-9]+}} %__slang_resource_heap_0 %{{[0-9]+}}

//WGSL-DAG: var _slang_resource_heap_{{[0-9]+}} : binding_array<texture_2d<f32>>
//WGSL-DAG: var _slang_resource_heap_{{[0-9]+}} : binding_array<sampler>
//WGSL: textureSampleLevel((_slang_resource_heap_{{[0-9]+}}[cb_0.tex_0.x]), (_slang_resource_heap_{{[0-9]+}}[cb_0.samp_0.x])
[numthreads(1, 1, 1)]
void computeMain()
{
    outBuf[0] = cb.tex.SampleLevel(cb.samp, float2(0.5, 0.5), 0.0);
}
