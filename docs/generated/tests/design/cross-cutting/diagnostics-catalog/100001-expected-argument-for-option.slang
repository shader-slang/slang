//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=source/compiler-core/slang-misc-diagnostic-defs.h
//META: doc_section_digest=2fe70a94788fe36eec451a52425c30e7ed706494615860f7970cc92816aee3af
//META: purpose=Fires diagnostic E100001 (expectedArgumentForOption) - expected an argument for command-line option
//META: intent=negative
//META: pipeline_stage=preprocess
//META: catalog_code=100001
//META: catalog_name=expectedArgumentForOption
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// `-profile` requires a following value. Omitting it triggers the
// expected-argument diagnostic.

// `no-downstream-validation` is permanent here: the option under test, `-profile`,
// must stay the last argument, and `slang-test` appends
// `-validate-with-downstream-compiler` after it, which then becomes the profile name.
//TEST:SIMPLE(diag=CHECK,exit-code=1,no-downstream-validation):-target hlsl -entry main -stage compute -profile

[numthreads(1,1,1)]
void main() {}

//CHECK: 100001
