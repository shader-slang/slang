//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-13T00:00:00+00:00
//META: source_commit=c0e5ca5c55ff5ea6b210ac9418bac04728cc45e0
//META: doc_ref=docs/generated/design/target-pipelines/cuda.md#lowerimmutablebufferloadforcuda
//META: doc_section_digest=176050d5aa6473a960364c4e8306dcb0207b369af4a0a0c828054dd949a1f62f
//META: purpose=Boundary - a pointer has no __ldg overload, so a load whose leaf is a pointer reads its 64 bits through the uint64_t overload of __ldg and bit-casts them back to the pointer type.
//META: intent=boundary
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies the pointer arm of the type-directed rewrite. `__ldg` has
// no overload for a pointer, so the pass cannot map a pointer element
// straight to the intrinsic as it does for a scalar. It generates a
// load function that reads the 64 bits of the pointer through the
// `uint64_t` overload and bit-casts the result back to the pointer
// type. The CHECKs assert the generated function, the `__ldg` call on
// the bit-cast address inside it, and its use for the buffer read.

//TEST:SIMPLE(filecheck=CHECK):-target cuda -entry main -stage compute

StructuredBuffer<float*> roBuf;
RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    float* p = roBuf[tid.x];
    outputBuffer[tid.x] = *p;
}

// The pointer element survives in the parameter block as-is.
// CHECK: StructuredBuffer<float *> roBuf_{{[0-9]+}};
// The generated load function reads the pointer bits as a 64-bit integer.
// CHECK: __device__ float * slang_ldg_{{[0-9]+}}(float * * {{[A-Za-z0-9_]+}})
// CHECK: ulonglong {{[A-Za-z0-9_]+}} = __ldg((slang_bit_cast<ulonglong *>({{[A-Za-z0-9_]+}})));
// CHECK: return (slang_bit_cast<float *>({{[A-Za-z0-9_]+}}));
// The buffer read goes through that function.
// CHECK: = slang_ldg_{{[0-9]+}}((&(globalParams_{{[0-9]+}}->roBuf_{{[0-9]+}})[
