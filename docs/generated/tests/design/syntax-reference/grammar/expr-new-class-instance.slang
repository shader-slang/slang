//META: generated=true
//META: model=claude-opus-5-5
//META: generated_at=2026-12-07T22:44:51+00:00
//META: source_commit=599a3ed703158c682123bed4155a585ee4678090
//META: doc_ref=docs/generated/design/syntax-reference/grammar.md#expressions
//META: doc_section_digest=3994688da40c44101067ae522581121e1875932e81b3149551e77c8f03fcd011
//META: purpose=`NewExpr` parses as `'new' Type ('(' ArgList? ')')?` and yields an object whose members are then assignable.
//META: intent=functional
//META: pipeline_stage=parse
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies the NewExpr atom in its empty-argument-list form. The object is
// written to and then read back; printing 21 proves `new Box()` produced a
// real object rather than being parsed as something inert.
//
// The `class` declaration doubles as the ClassDecl production's positive
// case: NewExpr's operand has to be a reference type for the form to apply.
// Classes are a host-side feature, so the test is a CPU program rather than a
// compute shader.

//TEST:EXECUTABLE:

class Box
{
    int v;
}

export __extern_cpp int main()
{
    Box b = new Box();
    b.v = 21;
    printf("v=%d\n", b.v);
    return 0;
}
