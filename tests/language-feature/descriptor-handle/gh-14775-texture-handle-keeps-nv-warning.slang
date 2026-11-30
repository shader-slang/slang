// The other half of shader-slang/slang#14775: a `DescriptorHandle` of an NV-encodable
// texture/sampler kind really is a native `uint64` handle under `spvBindlessTextureNV`, so
// constructing one from a `uint64` value on a plain `spirv_1_6` target keeps the truthful
// `E41012 profile implicitly upgraded ... 'spvBindlessTextureNV'` warning (a hard E41013 error
// under `-restrictive-capability-check`). The companion test
// `gh-14775-buffer-handle-no-false-nv-warning.slang` pins the other half: non-encodable kinds
// (structured buffers, acceleration structures) are `uint2` heap indices on every SPIR-V target
// and must not pick up the NV requirement.

//DIAGNOSTIC_TEST:SIMPLE(filecheck=WARN,exit-code=0):-target spirv -profile spirv_1_6 -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=ERR,exit-code=2):-target spirv -profile spirv_1_6 -stage compute -entry computeMain -restrictive-capability-check

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var handle = Texture2D<float>.Handle(uint64_t(0));
    Texture2D<float> t = handle;
}

// WARN: warning[E41012]: profile implicitly upgraded
// WARN: spvBindlessTextureNV
// ERR: error[E41013]: entry point uses capabilities not in specified profile
// ERR: Missing capabilities are: 'spvBindlessTextureNV'
