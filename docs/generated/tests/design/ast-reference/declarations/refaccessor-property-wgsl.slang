//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/ast-reference/declarations.md#accessordecl-family
//META: doc_section_digest=03169737d36df2cb366066a627de816d73fb2852ec3bfa331a119195dabda0c0
//META: purpose=A RefAccessorDecl (`ref`) keeps the property assignable, and the HLSL backend compiles the assignment through it.
//META: intent=expansion
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies the same `ref` accessor claim on WGSL, where the accessor becomes a
// helper returning `ptr<function, i32>` into the backing field. The CHECKs pin
// the pointer-returning signature, the field return, and the call used as an
// assignment target.

// Note: this `ref` accessor has a body, which user code may only write with `-experimental-feature` (E30136 otherwise), so every directive must pass it.
// TODO: Remove `no-downstream-validation` when the WGSL output is valid.
// The output assigns to the result of a function call, which is not an l-value in WGSL.
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry main -stage compute -experimental-feature

struct Cell
{
    int _v;
    property int value
    {
        get { return _v; }
        [mutating] ref { return _v; }
    }
}

//TEST_INPUT: set outBuf = out ubuffer(data=[0], stride=4)
RWStructuredBuffer<int> outBuf;

//WGSL: fn Cell_value_ref_0({{.*}}ptr<function, Cell_0>){{.*}}-> ptr<function, i32>
//WGSL: return {{.*}}._v_{{[0-9]+}};
//WGSL: Cell_value_ref_0({{.*}}) = i32(13);
[shader("compute")]
[numthreads(1,1,1)]
void main()
{
    Cell c;
    c._v = 0;
    c.value = 13;
    outBuf[0] = c.value;
}
