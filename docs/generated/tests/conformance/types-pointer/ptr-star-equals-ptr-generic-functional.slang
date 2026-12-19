//META: generated=true
//META: model=claude-sonnet-4-6
//META: generated_at=2026-06-02T07:02:32+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/language-reference/types-pointer.md#syntax
//META: doc_section_digest=3eac3aff8a5d5daa072f3cad641be3c7b7a2f0e1ecf59515c5939a7a993d85ec
//META: purpose=`T*` is equivalent to `Ptr<T, Access.ReadWrite, AddressSpace.Device>`; a value of type `T*` is assignable to the fully-qualified Ptr form and vice versa.
//META: intent=functional
//META: pipeline_stage=check
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that `T*` and `Ptr<T, Access.ReadWrite, AddressSpace.Device>` are the same type.
// Assigns a `T*` value directly to the fully-qualified `Ptr<>` form without a cast;
// CHECK asserts both variables read the same value, confirming the two spellings are
// interchangeable and no conversion is required.
//TEST:INTERPRET(filecheck=CHECK):

void main()
{
    int x = 42;
    int* p1 = __getAddress(x);
    Ptr<int, Access.ReadWrite, AddressSpace.Device> p2 = p1;
    //CHECK: 42 42
    printf("%d %d\n", *p1, *p2);
}
