//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=source/slang/slang-diagnostics.lua
//META: doc_section_digest=1f2e8534b4863bac46d6e49ff47196f47e4d400a446ae27b1bfef90079781dca
//META: purpose=E30079 (cannot-take-constant-pointers) fired only on the removed operator& spelling; the __getAddress spelling takes a const local without that diagnostic
//META: intent=negative
//META: pipeline_stage=check
//META: catalog_code=30079
//META: catalog_name=cannot-take-constant-pointers
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// E30079 fired when the removed `&` operator took a const object's address. With the
// operator gone, `__getAddress` on a const local reaches no const check on this target,
// so the catalog entry's trigger is gone; this file now pins that the spelling compiles
// and that no E30079 is produced. The diagnostic remains registered for modules that
// link against the builtin declaration directly.

//TEST:SIMPLE(diag=CHECK,non-exhaustive,exit-code=0):

void main()
{
    const int x = 5;
    int* p = __getAddress(x);
}
