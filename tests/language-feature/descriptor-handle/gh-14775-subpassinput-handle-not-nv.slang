// `SubpassInput` shares the texture `DescriptorKind` but is NOT NV-encodable
// (`isBindlessTextureNVEncodableResourceType` classifies by IR type, not `DescriptorKind`;
// see `gh-13070-subpass-input-not-nv-encodable.slang` for the heap-conversion path). This test
// drives a SubpassInput through the `uint64` `DescriptorHandle` constructor specifically: it
// must construct warning-free on plain `spirv_1_6` (with `-warnings-as-errors all`), pinning the
// constructor's guard against a future "simplification" that re-keys it on
// `DescriptorKind.Texture` — which would pass every other test in this family (the buffer test
// covers a buffer kind, the retention tests cover encodable kinds) while silently re-introducing
// the false `E41012` this family removes (shader-slang/slang#14775 / #14776).

//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -profile spirv_1_6 -stage fragment -entry fragmentMain -warnings-as-errors all

[shader("fragment")]
void fragmentMain()
{
    //CHECK-NOT: BindlessTextureNV
    //CHECK-NOT: SPV_NV_bindless_texture
    //CHECK: OpEntryPoint Fragment
    var handle = SubpassInput<float4>.Handle(uint64_t(0));
    SubpassInput<float4> si = handle;
    float4 v = si.SubpassLoad();
}
