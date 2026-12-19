//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/ir-reference/generics-and-existentials.md#makeexistential
//META: doc_section_digest=3c0cd4082bd3266d446667eea23ba12280943a5a887c659045a3b6337aa076b0
//META: purpose=A makeExistential whose payload is a multi-field struct still emits the same two-operand makeExistential(value, witness) shape with result type %IFoo.
//META: intent=boundary
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.
// Boundary on payload size: packing does not decompose the value. A three-field
// struct is widened to `IFoo`, and the CHECK asserts the same single
// two-operand inst as the trivial payload case — no per-field packing appears.
//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -dump-ir -o - -entry main -stage compute

interface IFoo { int run(int x); };

struct Big : IFoo
{
    int a;
    int b;
    int c;
    int run(int x) { return a + b + c + x; }
};

uniform int inVal;
uniform RWStructuredBuffer<int> buf;

[numthreads(1, 1, 1)]
void main()
{
    Big big;
    big.a = inVal;
    big.b = inVal + 1;
    big.c = inVal + 2;
    IFoo i = big;
    buf[0] = i.run(inVal);
}

// CHECK: let  %{{[A-Za-z0-9_]+}} : %IFoo = makeExistential(%{{[A-Za-z0-9_]+}}, %{{[A-Za-z0-9_]+}})
