//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-13T00:00:00+00:00
//META: source_commit=c0e5ca5c55ff5ea6b210ac9418bac04728cc45e0
//META: doc_ref=docs/generated/design/target-pipelines/cuda.md#lowerimmutablebufferloadforcuda
//META: doc_section_digest=176050d5aa6473a960364c4e8306dcb0207b369af4a0a0c828054dd949a1f62f
//META: purpose=Boundary - a struct with a pointer field still gets a generated slang_ldg load function, because the field walk loads the pointer field through the uint64_t overload of __ldg.
//META: intent=boundary
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that a pointer field does not send a struct down the
// discard path. A struct is a recognized type op, so the pass builds
// a per-field load function. The pointer field has no direct `__ldg`
// overload, but the pass loads it through the `uint64_t` overload, so
// the field walk finishes and the function is kept. The CHECKs assert
// the pointer load function, the struct load function that calls it
// for field `p`, and the use of the struct load function for the
// buffer read.

//TEST:SIMPLE(filecheck=CHECK):-target cuda -entry main -stage compute

struct Rec
{
    float* p;
};

StructuredBuffer<Rec> roBuf;
RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    Rec r = roBuf[tid.x];
    outputBuffer[tid.x] = *r.p;
}

// CHECK: StructuredBuffer<Rec_{{[0-9]+}}> roBuf_{{[0-9]+}};
// The pointer field is read as a 64-bit integer.
// CHECK: __ldg((slang_bit_cast<ulonglong *>({{[A-Za-z0-9_]+}})));
// The struct load function loads field `p` through the pointer load function.
// CHECK: __device__ Rec_{{[0-9]+}} slang_ldg_{{[0-9]+}}(Rec_{{[0-9]+}} * {{[A-Za-z0-9_]+}})
// CHECK: = slang_ldg_{{[0-9]+}}(&{{[A-Za-z0-9_]+}}->p_{{[0-9]+}});
// The buffer read goes through the struct load function.
// CHECK: = slang_ldg_{{[0-9]+}}((&(globalParams_{{[0-9]+}}->roBuf_{{[0-9]+}})[
