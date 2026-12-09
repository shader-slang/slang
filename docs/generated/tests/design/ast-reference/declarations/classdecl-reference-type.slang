//META: generated=true
//META: model=claude-opus-5-5
//META: generated_at=2026-12-07T22:44:51+00:00
//META: source_commit=599a3ed703158c682123bed4155a585ee4678090
//META: doc_ref=docs/generated/design/ast-reference/declarations.md#aggtypedecl-structdecl-classdecl-enumdecl
//META: doc_section_digest=e899cc0803999820cd90ccc66d71078646ccd75a709e1801316ef7df32b9d638
//META: purpose=A ClassDecl declares a reference-type aggregate constructed with `new`.
//META: intent=functional
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that a class is the reference-type aggregate variant, allocated
// with `new` rather than copied like a struct. The program copies `a` into
// `b`, writes through `b`, and prints `a.v`; the output is the written value
// 8, which only holds under reference semantics (a value-type struct would
// leave `a.v` at 7). `hlslclassdecl-value-type.slang` is the value-type
// counterpart.
//
// Classes are a host-side feature: a GPU shader kernel cannot allocate one, so
// the test is a CPU program rather than a compute shader.

//TEST:EXECUTABLE:

class C
{
    int v;
    __init(int x) { v = x; }
}

export __extern_cpp int main()
{
    C a = new C(7);
    C b = a;
    b.v = 8;
    printf("a.v=%d\n", a.v);
    return 0;
}
