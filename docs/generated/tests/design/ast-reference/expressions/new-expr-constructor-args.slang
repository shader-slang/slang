//META: generated=true
//META: model=claude-opus-5-5
//META: generated_at=2026-12-07T22:44:51+00:00
//META: source_commit=599a3ed703158c682123bed4155a585ee4678090
//META: doc_ref=docs/generated/design/ast-reference/expressions.md#nodes
//META: doc_section_digest=26c797434ab51700cf84e595593cca11917ffceaff2d95c7a0504524e997316e
//META: purpose=A NewExpr `new T(...)` passes its arguments to the class constructor, so the allocated instance carries the constructor-computed field value.
//META: intent=functional
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// The allocation form takes an argument list, so `new T(args)` has to resolve
// to the class's constructor the same way `T(args)` does for a struct. The
// constructor here doubles its argument; the printed value is only 8 if the
// argument list reached the constructor.
//
// Classes are a host-side feature: a GPU shader kernel cannot allocate one, so
// the test is a CPU program rather than a compute shader.

//TEST:EXECUTABLE:

class Counter
{
    int v;
    __init(int start) { v = start * 2; }
}

export __extern_cpp int main()
{
    Counter c = new Counter(4);
    printf("v=%d\n", c.v);
    return 0;
}
