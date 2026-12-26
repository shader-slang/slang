//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/ir-reference/generics-and-existentials.md#existential-destructuring
//META: doc_section_digest=59ca2bd8731bf919acc61227eb63a2db1afddf7a5ef57d94dd8669ddfc2dfd15
//META: purpose=Dispatching through an interface-typed value produces extractExistentialType of that value, whose result type is Type.
//META: intent=functional
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.
// Verifies the type projection and, specifically, that it yields a *type* as a
// value rather than becoming the concrete type itself. The CHECK reads the
// binding's declared type and asserts it is `Type`, so the recovered concrete
// type is the projection's result, not its annotation.
//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -dump-ir -o - -entry main -stage compute

interface IFoo { int run(int x); };
struct A : IFoo { int run(int x) { return x + 1; } };

uniform int inVal;
uniform RWStructuredBuffer<int> buf;

[numthreads(1, 1, 1)]
void main()
{
    A a;
    IFoo i = a;
    buf[0] = i.run(inVal);
}

// CHECK: let  [[E:%[A-Za-z0-9_]+]] : %IFoo = makeExistential(
// CHECK: let  %{{[A-Za-z0-9_]+}} : Type = extractExistentialType([[E]])
