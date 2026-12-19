//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=source/slang/slang-diagnostics.lua
//META: doc_section_digest=1f2e8534b4863bac46d6e49ff47196f47e4d400a446ae27b1bfef90079781dca
//META: purpose=E30079 (cannot-take-constant-pointers) fired only on the removed operator& spelling; the __getAddress spelling takes a const local without that diagnostic
//META: intent=functional
//META: pipeline_stage=check
//META: catalog_code=30079
//META: catalog_name=cannot-take-constant-pointers
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// E30079 fired when the removed `&` operator took a const object's address. With the
// operator gone, `__getAddress` on a const local reaches no const check on this target,
// so the catalog entry's trigger is gone; this file now pins that the spelling compiles
// and that no E30079 is produced. The pinned invariant: a mutable pointer to a const
// local is accepted (its const-correctness is tracked in shader-slang/slang#15344).
// The diagnostic itself remains registered — the builtin declaration it keyed on stays
// for modules serialized by older compilers, whose IR can still reference it, but no
// Slang source path can produce the diagnostic any more.

//TEST:SIMPLE(exit-code=0):

void main()
{
    const int x = 5;
    int* p = __getAddress(x);
}
