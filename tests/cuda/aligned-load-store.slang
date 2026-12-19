//TEST:SIMPLE(filecheck=WRAPPER): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=PTX): -target ptx -entry computeMain -stage compute

// On CUDA, `loadAligned<N>` and `storeAligned<N>` through a device pointer access the
// memory through a wrapper struct declared with `__align__(N)`, provided that the pointee
// is not already aligned to `N` and that its size is a multiple of `N`.

// `P` aligned to 16 bytes is the only combination below that satisfies both conditions.
// WRAPPER-NOT: __align__
// WRAPPER: struct __align__(16) P_aligned16
// WRAPPER-NOT: __align__

// PTX: ld.global.v2.f32
// PTX: st.global.v2.f32
// PTX: ld.global.v4.f32
// PTX-NOT: ld.global.nc.v4.f32
// PTX: st.global.v4.f32
// PTX: ld.global.nc.v4.f32

uniform float4* data;
uniform float* scalarData;

// `float4` is 16-byte aligned on CUDA, and so is `C`.
struct C { float4 v0; float4 v1; }
uniform C* mutableData;
uniform C* outputData;
uniform ImmutablePtr<C> readOnlyData;
groupshared float sharedData;

// `P` is 4-byte aligned and 16 bytes large.
struct P { float3 xyz; float w; }
uniform P* packedData;
uniform ImmutablePtr<P> readOnlyPackedData;
groupshared P sharedPackedData;

// `Q` is 4-byte aligned and 20 bytes large.
struct Q { float3 xyz; float w; float extra; }
uniform Q* oddSizedData;

// CUDA-LABEL: void computeMain()

[numthreads(1,1,1)]
void computeMain()
{
    var v = loadAligned<8>((float2x4*)data);
    storeAligned<16>((float2x4*)data + 1, v);

    var scalarValue = loadAligned<4>(scalarData);
    storeAligned<4>(scalarData, scalarValue + 1.0f);

    sharedData = 0.0f;
    var sharedValue = loadAligned<4>(__getAddress(sharedData));
    storeAligned<4>(__getAddress(sharedData), sharedValue + 1.0f);

    // `C` is aligned to 16 bytes already, so that these accesses need no wrapper.
    // CUDA: C_0 mutableValue_0 = *globalParams_0->mutableData_0;
    // CUDA: *globalParams_0->mutableData_0 = mutableValue_0;
    var mutableValue = loadAligned<16>(mutableData);
    mutableValue.v0 += 1.0f;
    storeAligned<16>(mutableData, mutableValue);

    // CUDA: = slang_ldg_{{[0-9]+}}(globalParams_0->readOnlyData_0);
    // CUDA: *globalParams_0->outputData_0 = immutableValue_0;
    var immutableValue = loadAligned<16>(readOnlyData);
    immutableValue.v0 += 2.0f;
    storeAligned<16>(outputData, immutableValue);

    // Accesses to `P` with an alignment of 16 bytes go through the wrapper.
    // CUDA: P_0 packedValue_0 = (*(slang_bit_cast<P_aligned16_0 *>(globalParams_0->packedData_0))).val_0;
    // CUDA: (slang_bit_cast<P_aligned16_0 *>(globalParams_0->packedData_0))->val_0 = packedValue_0;
    var packedValue = loadAligned<16>(packedData);
    packedValue.w += 1.0f;
    storeAligned<16>(packedData, packedValue);

    // An aligned load from an immutable location uses both the wrapper and `__ldg`.
    // CUDA: = slang_ldg_{{[0-9]+}}((slang_bit_cast<P_aligned16_0 *>(globalParams_0->readOnlyPackedData_0)));
    // CUDA: (slang_bit_cast<P_aligned16_0 *>(globalParams_0->packedData_0 + int(1)))->val_0 = immutablePackedValue_0;
    var immutablePackedValue = loadAligned<16>(readOnlyPackedData);
    immutablePackedValue.w += 2.0f;
    storeAligned<16>(packedData + 1, immutablePackedValue);

    // A wrapper around `float` or `Q` aligned to 16 bytes would be larger than the type
    // itself, and an access through it would touch the bytes that follow the value.
    // CUDA: *(globalParams_0->scalarData_0 + int(1)) = *(globalParams_0->scalarData_0 + int(1)) + 1.0f;
    // CUDA: Q_0 oddSizedValue_0 = *globalParams_0->oddSizedData_0;
    // CUDA: *globalParams_0->oddSizedData_0 = oddSizedValue_0;
    var overAlignedScalarValue = loadAligned<16>(scalarData + 1);
    storeAligned<16>(scalarData + 1, overAlignedScalarValue + 1.0f);

    var oddSizedValue = loadAligned<16>(oddSizedData);
    oddSizedValue.extra += 1.0f;
    storeAligned<16>(oddSizedData, oddSizedValue);

    // The address of a `groupshared` variable is not a device pointer.
    // CUDA: P_0 sharedPackedValue_0 = *&sharedPackedData_0;
    // CUDA: *&sharedPackedData_0 = sharedPackedValue_0;
    sharedPackedData.w = 0.0f;
    var sharedPackedValue = loadAligned<16>(__getAddress(sharedPackedData));
    sharedPackedValue.w += 1.0f;
    storeAligned<16>(__getAddress(sharedPackedData), sharedPackedValue);
}
