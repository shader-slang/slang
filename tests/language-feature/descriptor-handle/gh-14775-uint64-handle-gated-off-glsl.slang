// The `uint64` `DescriptorHandle` constructor is gated on the `spirv` / `cuda` target families
// (shader-slang/slang#14775 / #14776): the NV `uint64` handle encoding is SPIR-V-only, and the
// GLSL text emitter cannot reconcile a `uint64` value with the `uint2` heap-index
// representation — so on `-target glsl` the constructor must stay unavailable with a capability
// diagnostic, exactly as on HLSL/WGSL/Metal (each non-satisfiable family is pinned by its own
// command below, so a regression that widens one specific family cannot slip through a single
// target's pin; Metal matters most because it is the one text emitter with a native path for
// this cast, so a family-widening regression there would compile-and-emit rather than cleanly
// error). Before the #14775 fix the shared constructor's
// `[require(spvBindlessTextureNV, ...)]` produced that diagnostic by accident of the NV
// capability being unsatisfiable on these targets; a regression that widens the declared
// requirement back to a `glsl`-inclusive family would instead compile silently and emit
// ill-typed GLSL (`0UL.x`). This test pins the diagnostic for both a non-encodable and an
// encodable kind.

//DIAGNOSTIC_TEST:SIMPLE(filecheck=BUF,exit-code=2):-target glsl -stage compute -entry bufferMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=TEX,exit-code=2):-target glsl -stage compute -entry textureMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=BUFH,exit-code=2):-target hlsl -stage compute -entry bufferMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=TEXH,exit-code=2):-target hlsl -stage compute -entry textureMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=BUFW,exit-code=2):-target wgsl -stage compute -entry bufferMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=TEXW,exit-code=2):-target wgsl -stage compute -entry textureMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=BUFM,exit-code=2):-target metal -stage compute -entry bufferMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=TEXM,exit-code=2):-target metal -stage compute -entry textureMain

[shader("compute")]
[numthreads(1, 1, 1)]
void bufferMain()
{
    var buffer = RWStructuredBuffer<float>.Handle(0);
//BUF: error[E36107]: unavailable features in entry point
//BUF: not available in 'compute' stage for 'glsl' compilation target
//BUF: see using of 'DescriptorHandle.init'
//BUFH: error[E36107]: unavailable features in entry point
//BUFH: not available in 'compute' stage for 'hlsl' compilation target
//BUFW: error[E36107]: unavailable features in entry point
//BUFW: not available in 'compute' stage for 'wgsl' compilation target
//BUFM: error[E36107]: unavailable features in entry point
//BUFM: not available in 'compute' stage for 'metal' compilation target
}

[shader("compute")]
[numthreads(1, 1, 1)]
void textureMain()
{
    var handle = Texture2D<float>.Handle(uint64_t(0));
//TEX: error[E36107]: unavailable features in entry point
//TEX: not available in 'compute' stage for 'glsl' compilation target
//TEX: see using of 'DescriptorHandle.init'
//TEXH: error[E36107]: unavailable features in entry point
//TEXH: not available in 'compute' stage for 'hlsl' compilation target
//TEXW: error[E36107]: unavailable features in entry point
//TEXW: not available in 'compute' stage for 'wgsl' compilation target
//TEXM: error[E36107]: unavailable features in entry point
//TEXM: not available in 'compute' stage for 'metal' compilation target
}
