//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-09-11T00:00:00+00:00
//META: source_commit=48c746dc1eda1c6e2aa98c17bbdb7a645c24a048
//META: doc_ref=docs/generated/design/syntax-reference/grammar.md#-disambiguation
//META: doc_section_digest=9af1f98685cb612077da94d031ef06cdcc2d4768b2522616e45c9ae531a49988
//META: purpose=Inside an open generic argument list a bare `>` is unavailable as an operator and closes the list, while a parenthesised `>` compares and `<` keeps its normal precedence.
//META: intent=negative
//META: pipeline_stage=parse
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// `genericDepth` is incremented on entering a generic argument list, and
// while it is non-zero `GetOpLevel` returns `Precedence::Invalid` for `>`. A
// bare `>` therefore closes the argument list rather than comparing, and the
// parse then fails on the second `>`. `ScopedGenericDepthReset` sets the depth
// to zero inside `()`, so the parenthesised `>` on the line above compares.
// That line and the `<` line are the controls: they are annotated with
// nothing, so exhaustive mode asserts that only the bare `>` is rejected.

//TEST:SIMPLE(diag=CHECK):-target hlsl -entry main -stage compute

struct A<let N : int> { int v; }

static const int gX = 1;
static const int gY = 2;

RWStructuredBuffer<int> gOut;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    A<(gX < gY)> less;
    less.v = 1;
    A<(gX > gY)> greaterInParens;
    greaterInParens.v = 2;
    A<gX > gY> greater;
//CHECK:     ^ unexpected token
//CHECK:     ^ unexpected '>', expected ';'
//CHECK:       ^^^^^^^ undefined identifier
//CHECK:       ^^^^^^^ undefined identifier 'greater'.
    gOut[0] = less.v + greaterInParens.v;
}
