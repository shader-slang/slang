//META: generated=true
//META: model=claude-opus-5-5
//META: generated_at=2026-12-07T22:44:51+00:00
//META: source_commit=599a3ed703158c682123bed4155a585ee4678090
//META: doc_ref=docs/generated/design/ast-reference/expressions.md#nodes
//META: doc_section_digest=26c797434ab51700cf84e595593cca11917ffceaff2d95c7a0504524e997316e
//META: purpose=A NewExpr `new T()` allocates a class instance whose fields are writable and readable back through the resulting reference.
//META: intent=functional
//META: pipeline_stage=check
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// `new` is the allocation form of a call expression and is only meaningful for
// a class (reference) type. Classes are a host-side feature: a GPU shader
// kernel cannot allocate one, so the test is a CPU program rather than a
// compute shader. A class instance is allocated, a field is written through
// the resulting reference, and the field is read back through a second
// reference to the same object. The printed value proves both that the
// allocation produced a real object and that the two references share it.

//TEST:EXECUTABLE:

class Counter { int v; }

export __extern_cpp int main()
{
    Counter c = new Counter();
    c.v = 9;
    Counter alias = c;
    printf("v=%d\n", alias.v);
    return 0;
}
