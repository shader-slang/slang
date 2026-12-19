//META: generated=true
//META: model=claude-sonnet-4-6
//META: generated_at=2026-06-02T07:02:32+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/language-reference/types-pointer.md#syntax
//META: doc_section_digest=7d0d8d99e81aaca2b6f41962be8f0bffe859a83dddeba6909e61b74e024ba2ff
//META: purpose=`__getAddress(obj)` yields a pointer to the object whose dereference gives back the original value (the `&` operator is removed from the language).
//META: intent=functional
//META: pipeline_stage=runtime
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that `__getAddress(obj)` produces a pointer to the object (the `&` operator is removed).
// Takes the address of a local int, then reads back through the pointer;
// CHECK asserts the printed value equals the original, confirming the
// address-of operator yields a usable, non-stale pointer.
//TEST:INTERPRET(filecheck=CHECK):

void main()
{
    int a = 7;
    int* pa = __getAddress(a);
    //CHECK: 7
    printf("%d\n", *pa);
}
