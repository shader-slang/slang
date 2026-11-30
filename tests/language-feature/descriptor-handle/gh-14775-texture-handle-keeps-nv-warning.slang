// The other half of shader-slang/slang#14775: a `DescriptorHandle` of an NV-encodable
// texture/sampler kind really is a native `uint64` handle under `spvBindlessTextureNV`, so
// constructing one from a `uint64` value on a plain `spirv_1_6` target keeps the truthful
// `E41012 profile implicitly upgraded ... 'spvBindlessTextureNV'` warning (a hard E41013 error
// under `-restrictive-capability-check`). The companion test
// `gh-14775-buffer-handle-no-false-nv-warning.slang` pins the other half: non-encodable kinds
// (structured buffers, acceleration structures) are `uint2` heap indices on every SPIR-V target
// and must not pick up the NV requirement. A texel-buffer kind is included here as well:
// `Buffer<T>` / `RWBuffer<T>` are buffer-shaped `_Texture` kinds and therefore NV-encodable, so
// they share the texture row of the table. The third command compiles with NO explicit
// `-profile`: the late-capability requirement is diagnosed there too — the declared-attribute
// path used to stay silent without a specific profile request, so the no-profile warning is a
// deliberate, truthful delta of the late-require mechanism.

//DIAGNOSTIC_TEST:SIMPLE(filecheck=WARN,exit-code=0):-target spirv -profile spirv_1_6 -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(filecheck=ERR,exit-code=2):-target spirv -profile spirv_1_6 -stage compute -entry computeMain -restrictive-capability-check
//DIAGNOSTIC_TEST:SIMPLE(filecheck=NOPROFILE,exit-code=0):-target spirv -stage compute -entry computeMain

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var handle = Texture2D<float>.Handle(uint64_t(0));
    // Converting to the resource type mirrors real usage of a constructed handle.
    Texture2D<float> t = handle;
    // A texel buffer is a buffer-shaped `_Texture`, so it is NV-encodable and draws the same
    // truthful warning.
    var texelBuffer = RWBuffer<float>.Handle(uint64_t(0));
    RWBuffer<float> tb = texelBuffer;
}

// WARN: warning[E41012]: profile implicitly upgraded
// WARN: spvBindlessTextureNV
// ERR: error[E41013]: entry point uses capabilities not in specified profile
// ERR: Missing capabilities are: 'spvBindlessTextureNV'
// NOPROFILE: warning[E41012]: profile implicitly upgraded
// NOPROFILE: spvBindlessTextureNV
