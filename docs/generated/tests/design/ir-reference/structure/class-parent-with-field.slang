//META: generated=true
//META: model=claude-opus-5-5
//META: generated_at=2026-12-07T22:44:51+00:00
//META: source_commit=599a3ed703158c682123bed4155a585ee4678090
//META: doc_ref=docs/generated/design/ir-reference/structure.md#struct-internals
//META: doc_section_digest=02fe24b354f7b44d3d21cb346b9763109b397604498e3603c0d1e3a5dd3787ba
//META: purpose=A class declaration lowers to a class parent opcode, a distinct spelling from struct, owning the same field children.
//META: intent=functional
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that the container role is shared but the opcode spelling is not:
// the class-vs-struct distinction survives lowering. CHECK requires the header
// to read `class %Counter : Type` (not `struct`) while the child row is the
// same `field(key, type)` form a struct uses.
//
// Classes are a host-side feature: a GPU shader kernel cannot allocate one, so
// the class is used from an exported CPU function and the module is compiled
// for host C++, which needs no entry point.

//TEST:SIMPLE(filecheck=CHECK):-target host-cpp -dump-ir

class Counter
{
    int n;
}

export __extern_cpp int main()
{
    Counter c = new Counter();
    c.n = 5;
    printf("%d\n", c.n);
    return 0;
}

// CHECK: class %Counter	: Type
// CHECK: field(%n, Int)
