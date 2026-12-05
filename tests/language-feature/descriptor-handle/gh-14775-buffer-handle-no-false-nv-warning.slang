// `RWStructuredBuffer<float>.Handle(0)` overload-resolves the scalar literal to the shared
// `DescriptorHandle.__init(uint64_t)`. That constructor used to declare
// `[require(spvBindlessTextureNV, ...)]` for every resource kind, so this structured-buffer
// handle inherited the NV *texture* capability and a plain `spirv_1_6` compile emitted a false
// `E41012 profile implicitly upgraded ... 'spvBindlessTextureNV'` — false twice over, because
// structured buffers never use the NV `uint64` representation (they are `uint2` heap indices on
// every SPIR-V target, see `isBindlessTextureNVEncodableResourceType`), and the upgrade is
// diagnostic-only, so the emitted SPIR-V never declares `BindlessTextureNV` either. This test
// compiles exactly the reported repro on plain SPIR-V with `-warnings-as-errors all`, so the
// E41012 warning would be a hard error if the capability scoping regressed; it also asserts the
// emitted module keeps the heap-index path (`OpAccessChain` into `%__slang_resource_heap`) and
// carries no NV capability or extension. See shader-slang/slang#14775.

//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -profile spirv_1_6 -stage compute -entry computeMain -warnings-as-errors all

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    //CHECK-NOT: BindlessTextureNV
    //CHECK-NOT: SPV_NV_bindless_texture
    //CHECK: OpEntryPoint
    //CHECK: OpAccessChain {{[^;]*}}%__slang_resource_heap
    var buffer = RWStructuredBuffer<float>.Handle(0);
    buffer[0] += 1.0f;
}
