//META: generated=true
//META: model=claude-sonnet-4-6
//META: generated_at=2026-06-02T07:02:32+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/language-reference/types-pointer.md#syntax
//META: doc_section_digest=7d0d8d99e81aaca2b6f41962be8f0bffe859a83dddeba6909e61b74e024ba2ff
//META: purpose=Writing through dereference (`*p = v`) mutates the pointed-to object; the mutation is visible at the original variable.
//META: intent=functional
//META: pipeline_stage=runtime
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that `*p` is a writable l-value: assigning to it mutates the original object.
// Takes `&x`, writes a new value through the pointer, then reads `x` directly;
// CHECK asserts the original variable reflects the write.
//TEST:INTERPRET(filecheck=CHECK):

void main()
{
    int x = 10;
    int* p = __getAddress(x);
    *p = 99;
    //CHECK: 99
    printf("%d\n", x);
}
