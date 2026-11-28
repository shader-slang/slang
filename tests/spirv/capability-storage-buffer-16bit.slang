// Regression test for #8760: storage-buffer-only 16-bit access must emit
// `StorageBuffer16BitAccess` instead of `UniformAndStorageBuffer16BitAccess`,
// while uniform buffers still emit `UniformAndStorageBuffer16BitAccess` and
// mixed uniform + storage buffers emit only the stronger capability without
// duplicating `StorageBuffer16BitAccess`.

// Pure RWStructuredBuffer<uint16_t> across SPIR-V profiles (exact #8760 repro).
// On spirv_1_3, Slang lowers the SSBO to `Uniform` + `BufferBlock` and also emits an interior
// `OpTypePointer Uniform %ushort`; SSBO16_13 confirms that interior pointer still yields only
// `StorageBuffer16BitAccess`.
//TEST:SIMPLE(filecheck=SSBO16_13): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_RW_UINT16
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_RW_UINT16
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_5 -DCASE_RW_UINT16
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_6 -DCASE_RW_UINT16

// Pure StructuredBuffer<half> (read-only) and RWStructuredBuffer<nested struct/vec/mat/array>.
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_RO_HALF
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_RO_HALF
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_NESTED_STRUCT
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_NESTED_STRUCT

// Descriptor arrays of storage buffers (both SPIR-V 1.3 BufferBlock and 1.4+ StorageBuffer).
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_SSBO_ARRAY
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_SSBO_ARRAY
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_UNBOUNDED_SSBO_ARRAY
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_UNBOUNDED_SSBO_ARRAY

// ByteAddressBuffer / RWByteAddressBuffer with 16-bit load/store.
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_BYTE_ADDRESS
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_BYTE_ADDRESS

// ParameterBlock whose uniform data is 32-bit and only its storage buffer holds 16-bit data.
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_PARAM_BLOCK_SSBO_ONLY
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_4 -DCASE_PARAM_BLOCK_SSBO_ONLY

// Descriptor heap RWStructuredBuffer<uint16_t> (for descriptor-heap ConstantBuffer<T>, see
// `descriptor-heap-constant-buffer-small-types.slang` and the shared-block cases below).
//TEST:SIMPLE(filecheck=SSBO16): -target spirv-asm -profile spirv_1_5 -capability spvDescriptorHeapEXT -DCASE_DESC_HEAP_SSBO

// Pure storage-buffer 8-bit access across SPIR-V 1.3 (`Uniform` + `BufferBlock` needs
// `UniformAndStorageBuffer8BitAccess` + `SPV_KHR_8bit_storage`), 1.4 (`StorageBuffer8BitAccess`
// + `SPV_KHR_8bit_storage`), and 1.5 (`StorageBuffer8BitAccess`, core).
//TEST:SIMPLE(filecheck=UBO8_EXT): -target spirv-asm -profile spirv_1_3 -validate-with-downstream-compiler -DCASE_RW_UINT8
//TEST:SIMPLE(filecheck=SSBO8_EXT): -target spirv-asm -profile spirv_1_4 -DCASE_RW_UINT8
//TEST:SIMPLE(filecheck=SSBO8_CORE): -target spirv-asm -profile spirv_1_5 -DCASE_RW_UINT8

// Inline `spirv_asm` declaring `StorageBuffer8BitAccess` before or after an 8-bit SSBO must still
// declare `SPV_KHR_8bit_storage` on SPIR-V 1.3/1.4 and omit it on SPIR-V 1.5/1.6.
//TEST:SIMPLE(filecheck=SSBO8_ASM13_EXT): -target spirv-asm -profile spirv_1_3 -DCASE_ASM_BEFORE_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_EXT): -target spirv-asm -profile spirv_1_4 -DCASE_ASM_BEFORE_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_CORE): -target spirv-asm -profile spirv_1_5 -DCASE_ASM_BEFORE_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_CORE): -target spirv-asm -profile spirv_1_6 -DCASE_ASM_BEFORE_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_ASM13_EXT): -target spirv-asm -profile spirv_1_3 -DCASE_ASM_AFTER_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_EXT): -target spirv-asm -profile spirv_1_4 -DCASE_ASM_AFTER_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_CORE): -target spirv-asm -profile spirv_1_5 -DCASE_ASM_AFTER_SSBO8
//TEST:SIMPLE(filecheck=SSBO8_CORE): -target spirv-asm -profile spirv_1_6 -DCASE_ASM_AFTER_SSBO8

// Pure Uniform (ConstantBuffer / cbuffer / ParameterBlock / ConstantBuffer array) with 16-bit.
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_CONSTANT_BUFFER
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_CONSTANT_BUFFER
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_CBUFFER
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_CBUFFER
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_PARAM_BLOCK_UBO
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_PARAM_BLOCK_UBO
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_UBO_ARRAY
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_UBO_ARRAY

// Truly shared struct (`-fvk-use-scalar-layout` forces identical `S_natural` across UBO and
// embedded member) triggering `legalizeStructBlocks()` for:
// - single `ConstantBuffer<S>` + push-constant struct embedding `S`
// - descriptor array `ConstantBuffer<S> cb[2]` + push-constant struct embedding `S` (16-bit & 8-bit)
// - unbounded descriptor array `ConstantBuffer<S> cb[]` + push-constant struct embedding `S`
// - descriptor array `ConstantBuffer<S> cb[2]` + push-constant struct embedding `S items[2]`
// - descriptor-heap `ConstantBuffer<S>` + push-constant struct embedding `S` (16-bit & 8-bit,
//   multiple heap loads verifying a single deduplicated wrapper struct and `OpUntypedAccessChainKHR`)
// - single `ConstantBuffer<S>` referenced inside `spirv_asm` (`OpCopyObject $cb`)
// - descriptor array `ConstantBuffer<S> cb[2]` indexed via `spirv_asm` (`OpAccessChain` and
//   `OpInBoundsAccessChain` into a member field)
// - 32-bit control sharing `S32` across `ConstantBuffer<S32> cb[2]` and push constant
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_SINGLE_UBO
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -DCASE_SHARED_SINGLE_UBO
//TEST:SIMPLE(filecheck=SHARED_UBO16_SINGLE_ASM): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_SINGLE_UBO_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_SINGLE_ASM): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_SINGLE_UBO_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_SINGLE_ASM): -target spirv-asm -profile spirv_1_5 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_SINGLE_UBO_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_SINGLE_ASM): -target spirv-asm -profile spirv_1_6 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_SINGLE_UBO_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_UBO_ARRAY
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -DCASE_SHARED_UBO_ARRAY
//TEST:SIMPLE(filecheck=SHARED_UBO8_EXT): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_UBO_ARRAY_8
//TEST:SIMPLE(filecheck=SHARED_UBO8_EXT): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -DCASE_SHARED_UBO_ARRAY_8
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_UNBOUNDED_UBO_ARRAY
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -DCASE_SHARED_UNBOUNDED_UBO_ARRAY
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_ARRAY_MEMBER
//TEST:SIMPLE(filecheck=SHARED_UBO16): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -DCASE_SHARED_ARRAY_MEMBER
//TEST:SIMPLE(filecheck=SHARED_HEAP_UBO16): -target spirv-asm -profile spirv_1_5 -capability spvDescriptorHeapEXT -fvk-use-scalar-layout -DCASE_SHARED_DESC_HEAP_UBO
//TEST:SIMPLE(filecheck=SHARED_HEAP_UBO8): -target spirv-asm -profile spirv_1_5 -capability spvDescriptorHeapEXT -fvk-use-scalar-layout -DCASE_SHARED_DESC_HEAP_UBO_8
//TEST:SIMPLE(filecheck=SHARED_UBO16_ASM): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_UBO_ARRAY_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_ASM): -target spirv-asm -profile spirv_1_4 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_UBO_ARRAY_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_ASM): -target spirv-asm -profile spirv_1_5 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_UBO_ARRAY_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO16_ASM): -target spirv-asm -profile spirv_1_6 -fvk-use-scalar-layout -validate-with-downstream-compiler -DCASE_SHARED_UBO_ARRAY_ASM
//TEST:SIMPLE(filecheck=SHARED_UBO32_ARRAY): -target spirv-asm -profile spirv_1_3 -fvk-use-scalar-layout -DCASE_SHARED_UBO_ARRAY_32

// Mixed UBO + SSBO 16-bit in both declaration/use orders: only UniformAndStorageBuffer16BitAccess.
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_MIXED_SSBO_FIRST
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_MIXED_SSBO_FIRST
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_3 -DCASE_MIXED_UBO_FIRST
//TEST:SIMPLE(filecheck=UBO16): -target spirv-asm -profile spirv_1_4 -DCASE_MIXED_UBO_FIRST

// SSBO16-NOT: OpCapability UniformAndStorageBuffer16BitAccess
// SSBO16: OpCapability StorageBuffer16BitAccess
// SSBO16-NOT: OpCapability UniformAndStorageBuffer16BitAccess

// SSBO16_13-NOT: OpCapability UniformAndStorageBuffer16BitAccess
// SSBO16_13: OpCapability StorageBuffer16BitAccess
// SSBO16_13-NOT: OpCapability UniformAndStorageBuffer16BitAccess
// SSBO16_13: OpTypePointer Uniform %ushort

// UBO16-NOT: OpCapability StorageBuffer16BitAccess
// UBO16: OpCapability UniformAndStorageBuffer16BitAccess
// UBO16-NOT: OpCapability StorageBuffer16BitAccess

// SHARED_UBO16-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16: OpCapability UniformAndStorageBuffer16BitAccess
// SHARED_UBO16-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16-NOT: OpDecorate %SharedS_natural{{.*}} Block

// SHARED_UBO8_EXT-NOT: OpCapability StorageBuffer8BitAccess
// SHARED_UBO8_EXT: OpCapability UniformAndStorageBuffer8BitAccess
// SHARED_UBO8_EXT-NOT: OpCapability StorageBuffer8BitAccess
// SHARED_UBO8_EXT: OpExtension "SPV_KHR_8bit_storage"
// SHARED_UBO8_EXT-NOT: OpDecorate %SharedS8_natural{{.*}} Block

// SHARED_UBO16_SINGLE_ASM-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16_SINGLE_ASM: OpCapability UniformAndStorageBuffer16BitAccess
// SHARED_UBO16_SINGLE_ASM-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16_SINGLE_ASM-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_UBO16_SINGLE_ASM: OpDecorate [[SINGLE_WRAP:%_struct_[0-9]+]] Block
// SHARED_UBO16_SINGLE_ASM-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_UBO16_SINGLE_ASM: [[SINGLE_WRAP]] = OpTypeStruct %SharedS_natural
// SHARED_UBO16_SINGLE_ASM: [[SINGLE_INNER:%[0-9]+]] = OpAccessChain %_ptr_Uniform_SharedS_natural %cb %int_0
// SHARED_UBO16_SINGLE_ASM: OpCopyObject %_ptr_Uniform_SharedS_natural [[SINGLE_INNER]]

// SHARED_UBO16_ASM-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16_ASM: OpCapability UniformAndStorageBuffer16BitAccess
// SHARED_UBO16_ASM-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO16_ASM-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_UBO16_ASM: OpDecorate [[ASM_WRAP:%_struct_[0-9]+]] Block
// SHARED_UBO16_ASM-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_UBO16_ASM: [[ASM_WRAP]] = OpTypeStruct %SharedS_natural
// SHARED_UBO16_ASM: OpAccessChain %_ptr_Uniform_SharedS_natural %cb %i %int_0
// SHARED_UBO16_ASM: OpInBoundsAccessChain %ptrType %cb %i %int_0 %one

// SHARED_HEAP_UBO16-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_HEAP_UBO16: OpCapability UniformAndStorageBuffer16BitAccess
// SHARED_HEAP_UBO16-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_HEAP_UBO16-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_HEAP_UBO16: OpDecorate [[HEAP_WRAP:%_struct_[0-9]+]] Block
// SHARED_HEAP_UBO16-NOT: OpDecorate %SharedS_natural{{.*}} Block
// SHARED_HEAP_UBO16: [[HEAP_WRAP]] = OpTypeStruct %SharedS_natural
// SHARED_HEAP_UBO16-NOT: %_struct_{{.*}} = OpTypeStruct %SharedS_natural
// SHARED_HEAP_UBO16: [[HEAP_PTR0:%[0-9]+]] = OpBufferPointerEXT %_ptr_Uniform
// SHARED_HEAP_UBO16: OpUntypedAccessChainKHR %_ptr_Uniform [[HEAP_WRAP]] [[HEAP_PTR0]] %int_0
// SHARED_HEAP_UBO16: [[HEAP_PTR1:%[0-9]+]] = OpBufferPointerEXT %_ptr_Uniform
// SHARED_HEAP_UBO16: OpUntypedAccessChainKHR %_ptr_Uniform [[HEAP_WRAP]] [[HEAP_PTR1]] %int_0

// SHARED_HEAP_UBO8-NOT: OpCapability StorageBuffer8BitAccess
// SHARED_HEAP_UBO8-NOT: OpExtension "SPV_KHR_8bit_storage"
// SHARED_HEAP_UBO8: OpCapability UniformAndStorageBuffer8BitAccess
// SHARED_HEAP_UBO8-NOT: OpCapability StorageBuffer8BitAccess
// SHARED_HEAP_UBO8-NOT: OpExtension "SPV_KHR_8bit_storage"
// SHARED_HEAP_UBO8-NOT: OpDecorate %SharedS8_natural{{.*}} Block
// SHARED_HEAP_UBO8: OpDecorate [[HEAP8_WRAP:%_struct_[0-9]+]] Block
// SHARED_HEAP_UBO8-NOT: OpDecorate %SharedS8_natural{{.*}} Block
// SHARED_HEAP_UBO8: [[HEAP8_WRAP]] = OpTypeStruct %SharedS8_natural
// SHARED_HEAP_UBO8-NOT: %_struct_{{.*}} = OpTypeStruct %SharedS8_natural
// SHARED_HEAP_UBO8: [[HEAP8_PTR0:%[0-9]+]] = OpBufferPointerEXT %_ptr_Uniform
// SHARED_HEAP_UBO8: OpUntypedAccessChainKHR %_ptr_Uniform [[HEAP8_WRAP]] [[HEAP8_PTR0]] %int_0
// SHARED_HEAP_UBO8: [[HEAP8_PTR1:%[0-9]+]] = OpBufferPointerEXT %_ptr_Uniform
// SHARED_HEAP_UBO8: OpUntypedAccessChainKHR %_ptr_Uniform [[HEAP8_WRAP]] [[HEAP8_PTR1]] %int_0

// SHARED_UBO32_ARRAY-NOT: OpCapability StorageBuffer8BitAccess
// SHARED_UBO32_ARRAY-NOT: OpCapability StorageBuffer16BitAccess
// SHARED_UBO32_ARRAY-NOT: OpCapability UniformAndStorageBuffer8BitAccess
// SHARED_UBO32_ARRAY-NOT: OpCapability UniformAndStorageBuffer16BitAccess
// SHARED_UBO32_ARRAY-NOT: OpDecorate %SharedS32_natural{{.*}} Block
// SHARED_UBO32_ARRAY: OpDecorate [[ARR32_WRAP:%_struct_[0-9]+]] Block
// SHARED_UBO32_ARRAY-NOT: OpDecorate %SharedS32_natural{{.*}} Block
// SHARED_UBO32_ARRAY: [[ARR32_WRAP]] = OpTypeStruct %SharedS32_natural
// SHARED_UBO32_ARRAY: OpTypeArray [[ARR32_WRAP]] %int_2

// UBO8_EXT-NOT: OpCapability StorageBuffer8BitAccess
// UBO8_EXT: OpCapability UniformAndStorageBuffer8BitAccess
// UBO8_EXT-NOT: OpCapability StorageBuffer8BitAccess
// UBO8_EXT: OpExtension "SPV_KHR_8bit_storage"

// SSBO8_ASM13_EXT-DAG: OpCapability StorageBuffer8BitAccess
// SSBO8_ASM13_EXT-DAG: OpCapability UniformAndStorageBuffer8BitAccess
// SSBO8_ASM13_EXT: OpExtension "SPV_KHR_8bit_storage"

// SSBO8_EXT-NOT: OpCapability UniformAndStorageBuffer8BitAccess
// SSBO8_EXT: OpCapability StorageBuffer8BitAccess
// SSBO8_EXT-NOT: OpCapability UniformAndStorageBuffer8BitAccess
// SSBO8_EXT: OpExtension "SPV_KHR_8bit_storage"

// SSBO8_CORE-NOT: OpCapability UniformAndStorageBuffer8BitAccess
// SSBO8_CORE-NOT: OpExtension "SPV_KHR_8bit_storage"
// SSBO8_CORE: OpCapability StorageBuffer8BitAccess
// SSBO8_CORE-NOT: OpCapability UniformAndStorageBuffer8BitAccess
// SSBO8_CORE-NOT: OpExtension "SPV_KHR_8bit_storage"

#if defined(CASE_RW_UINT16)
[vk_binding(0, 0)] RWStructuredBuffer<uint16_t> data;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    data[0] = 42;
}

#elif defined(CASE_RO_HALF)
StructuredBuffer<half> src;
RWStructuredBuffer<float> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    dst[0] = float(src[0]);
}

#elif defined(CASE_NESTED_STRUCT)
struct Inner
{
    int16_t a;
    half4 v;
    matrix<half, 2, 2> m;
};

struct Outer
{
    Inner items[2];
    uint16_t tag;
};

RWStructuredBuffer<Outer> buf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    buf[0].items[1].a = int16_t(7);
    buf[0].items[0].v = half4(1.0h);
    buf[0].items[0].m[0][0] = 2.0h;
    buf[0].tag = uint16_t(3);
}

#elif defined(CASE_SSBO_ARRAY)
RWStructuredBuffer<uint16_t> bufs[2];

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    bufs[tid.x & 1][0] = uint16_t(tid.x);
}

#elif defined(CASE_UNBOUNDED_SSBO_ARRAY)
RWStructuredBuffer<half> bufs[];

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    bufs[NonUniformResourceIndex(tid.x)][0] = half(tid.x);
}

#elif defined(CASE_RW_UINT8)
RWStructuredBuffer<uint8_t> data;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    data[0] = uint8_t(7);
}

#elif defined(CASE_ASM_BEFORE_SSBO8)
RWStructuredBuffer<uint16_t> src;
RWStructuredBuffer<uint8_t> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    uint v = src[0];
    uint i = spirv_asm {
        OpCapability StorageBuffer8BitAccess;
        OpCopyObject $$uint result $v;
    };
    dst[i] = uint8_t(1);
}

#elif defined(CASE_ASM_AFTER_SSBO8)
RWStructuredBuffer<uint8_t> dst;
RWStructuredBuffer<uint> outIdx;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    dst[0] = uint8_t(1);
    uint v = uint(dst[0]);
    uint i = spirv_asm {
        OpCapability StorageBuffer8BitAccess;
        OpCopyObject $$uint result $v;
    };
    outIdx[0] = i;
}

#elif defined(CASE_BYTE_ADDRESS)
ByteAddressBuffer inBuf;
RWByteAddressBuffer outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    uint16_t a = inBuf.Load<uint16_t>(0);
    half b = inBuf.Load<half>(4);
    outBuf.Store<uint16_t>(0, a);
    outBuf.Store<half>(4, b);
}

#elif defined(CASE_PARAM_BLOCK_SSBO_ONLY)
struct PBData
{
    float scale;
    RWStructuredBuffer<half> values;
};
ParameterBlock<PBData> pb;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    pb.values[0] = half(pb.scale);
}

#elif defined(CASE_DESC_HEAP_SSBO)
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    RWStructuredBuffer<uint16_t> dst = ResourceDescriptorHeap[0];
    dst[tid.x] = uint16_t(42);
}

#elif defined(CASE_CONSTANT_BUFFER)
ConstantBuffer<half> cb;
RWStructuredBuffer<float> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    dst[0] = float(cb);
}

#elif defined(CASE_CBUFFER)
cbuffer MyCB
{
    uint16_t a;
    half b;
};
RWStructuredBuffer<float> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    dst[0] = float(a) + float(b);
}

#elif defined(CASE_PARAM_BLOCK_UBO)
struct PBData
{
    half scale;
    RWStructuredBuffer<float> values;
};
ParameterBlock<PBData> pb;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    pb.values[0] = float(pb.scale);
}

#elif defined(CASE_UBO_ARRAY)
struct CBItem
{
    uint16_t value;
};
ConstantBuffer<CBItem> cbs[2];
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    dst[0] = uint(cbs[tid.x & 1].value);
}

#elif defined(CASE_SHARED_SINGLE_UBO)
struct SharedS
{
    uint16_t a;
};
struct SharedW
{
    SharedS s;
};
ConstantBuffer<SharedS> cb;
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    dst[0] = uint(cb.a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_UBO_ARRAY)
struct SharedS
{
    uint16_t a;
};
struct SharedW
{
    SharedS s;
};
ConstantBuffer<SharedS> cb[2];
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    dst[0] = uint(cb[t.x & 1].a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_UBO_ARRAY_8)
struct SharedS8
{
    uint8_t a;
};
struct SharedW8
{
    SharedS8 s;
};
ConstantBuffer<SharedS8> cb[2];
[[vk::push_constant]] SharedW8 pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    dst[0] = uint(cb[t.x & 1].a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_UNBOUNDED_UBO_ARRAY)
struct SharedS
{
    uint16_t a;
};
struct SharedW
{
    SharedS s;
};
ConstantBuffer<SharedS> cb[];
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    dst[0] = uint(cb[NonUniformResourceIndex(t.x)].a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_ARRAY_MEMBER)
struct SharedS
{
    uint16_t a;
};
struct SharedW
{
    SharedS items[2];
};
ConstantBuffer<SharedS> cb[2];
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    dst[0] = uint(cb[t.x & 1].a) + uint(pc.items[t.x & 1].a);
}

#elif defined(CASE_SHARED_DESC_HEAP_UBO)
struct SharedS
{
    uint16_t a;
};
struct SharedW
{
    SharedS s;
};
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    ConstantBuffer<SharedS> u0 = ResourceDescriptorHeap[t.x];
    ConstantBuffer<SharedS> u1 = ResourceDescriptorHeap[t.x + 1];
    dst[t.x] = uint(u0.a) + uint(u1.a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_DESC_HEAP_UBO_8)
struct SharedS8
{
    uint8_t a;
};
struct SharedW8
{
    SharedS8 s;
};
[[vk::push_constant]] SharedW8 pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    ConstantBuffer<SharedS8> u0 = ResourceDescriptorHeap[t.x];
    ConstantBuffer<SharedS8> u1 = ResourceDescriptorHeap[t.x + 1];
    dst[t.x] = uint(u0.a) + uint(u1.a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_SINGLE_UBO_ASM)
struct SharedS
{
    uint16_t a;
    uint b;
};
struct SharedW
{
    SharedS s;
};
ConstantBuffer<SharedS> cb;
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    let u = spirv_asm {
        result:$$ConstantBuffer<SharedS> = OpCopyObject $cb;
    };
    dst[0] = u.b + uint(u.a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_UBO_ARRAY_ASM)
struct SharedS
{
    uint16_t a;
    uint b;
};
struct SharedW
{
    SharedS s;
};
ConstantBuffer<SharedS> cb[2];
[[vk::push_constant]] SharedW pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    uint i = t.x & 1;
    let u = spirv_asm {
        result:$$ConstantBuffer<SharedS> = OpAccessChain $cb $i;
    };
    uint bVal = spirv_asm {
        %ptrType = OpTypePointer Uniform $$uint;
        %one = OpConstant $$uint 1;
        %ptr:%ptrType = OpInBoundsAccessChain $cb $i %one;
        result:$$uint = OpLoad %ptr;
    };
    dst[0] = u.b + bVal + uint(u.a) + uint(pc.s.a);
}

#elif defined(CASE_SHARED_UBO_ARRAY_32)
struct SharedS32
{
    uint a;
};
struct SharedW32
{
    SharedS32 s;
};
ConstantBuffer<SharedS32> cb[2];
[[vk::push_constant]] SharedW32 pc;
RWStructuredBuffer<uint> dst;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 t : SV_DispatchThreadID)
{
    dst[0] = cb[t.x & 1].a + pc.s.a;
}

#elif defined(CASE_MIXED_SSBO_FIRST)
RWStructuredBuffer<uint16_t> ssbo;
ConstantBuffer<half> ubo;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    ssbo[0] = uint16_t(ubo);
}

#elif defined(CASE_MIXED_UBO_FIRST)
ConstantBuffer<half> ubo;
RWStructuredBuffer<uint16_t> ssbo;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    half v = ubo;
    ssbo[0] = uint16_t(v);
}

#endif
