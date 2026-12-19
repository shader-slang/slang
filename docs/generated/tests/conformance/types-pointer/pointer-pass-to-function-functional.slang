//META: generated=true
//META: model=claude-sonnet-4-6
//META: generated_at=2026-06-02T07:02:32+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/language-reference/types-pointer.md#syntax
//META: doc_section_digest=7d0d8d99e81aaca2b6f41962be8f0bffe859a83dddeba6909e61b74e024ba2ff
//META: purpose=A pointer can be passed as a function argument; mutations through the pointer parameter are visible at the call site.
//META: intent=functional
//META: pipeline_stage=runtime
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that a pointer passed to a function lets the callee mutate the caller's variable.
// Calls `addDelta(&x, 5)` which writes through `*p`; CHECK asserts `x` at the call site
// reflects the mutation, proving pointer parameters convey write access.
//TEST:INTERPRET(filecheck=CHECK):

void addDelta(int* p, int delta)
{
    *p = *p + delta;
}

void main()
{
    int x = 10;
    addDelta(__getAddress(x), 5);
    //CHECK: 15
    printf("%d\n", x);
}
