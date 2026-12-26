//META: generated=true
//META: model=claude-opus-4-8[1m]
//META: generated_at=2026-06-11T15:00:00+00:00
//META: source_commit=ef1068b5485e09b3a7afadba2e25f9541e29af42
//META: doc_ref=docs/generated/design/target-pipelines/hlsl.md#option-set-toggles
//META: doc_section_digest=fbeeea07809c9805840949444c53383bbc2008651cf6d8186e90c648ffe29510
//META: purpose=Verifies -line-directive-mode glsl emits GLSL-style numeric-file-id `#line N 0` directives rather than C-style `#line N "file"`.
//META: intent=characterization
//META: covers=source/slang/slang-options.cpp
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Characterization of -line-directive-mode glsl. GLSL `#line` directives carry
// a numeric file id instead of a quoted filename, so the same source emits
// `#line 3 0` under `glsl` mode where C-style mode emits `#line 3 "<file>"`.
// CHECK pins the GLSL numeric-id form; this exercises the line-directive-mode
// value-parse and emitter branch driven entirely by the CLI option.

// Emission fan-out: `-line-directive-mode` is read by the shared C-like source
// emitter, so every textual target honours it. GLSL already defaults to the
// numeric-id form, so its directive pins the form rather than a delta; Metal
// defaults to the C-style quoted-filename form, so it gets a paired default run
// (MTCSTY) that shows the delta; WGSL emits no `#line` at all by default, so
// the numeric-id directives appearing under `glsl` mode is itself the delta.
// spirv-asm never emits `#line` (debug info is carried by OpLine under `-g`),
// so it is recorded in the README Untested-claims table.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X1500: syntax error: unexpected integer '0l'
//TEST:SIMPLE(filecheck=GLSL,no-downstream-validation):-target hlsl -line-directive-mode glsl -entry main -stage compute
//TEST:SIMPLE(filecheck=GLNUM):-target glsl -line-directive-mode glsl -entry main -stage compute
// TODO: Remove `no-downstream-validation` when the Metal compiler accepts the output.
// `-line-directive-mode glsl` makes `#line` directives with a number in place of the file name,
// which the Metal compiler rejects.
//TEST:SIMPLE(filecheck=MTNUM,no-downstream-validation):-target metal -line-directive-mode glsl -entry main -stage compute
//TEST:SIMPLE(filecheck=MTCSTY):-target metal -entry main -stage compute
// TODO: Remove `no-downstream-validation` when the WGSL output is valid.
// The output has `#line` directives, which WGSL does not have.
//TEST:SIMPLE(filecheck=WGNUM,no-downstream-validation):-target wgsl -line-directive-mode glsl -entry main -stage compute

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    RWStructuredBuffer<int> b;
}

//GLSL: #line {{[0-9]+}} 0

//GLNUM: #line {{[0-9]+}} 0
//MTNUM: #line {{[0-9]+}} 0
//MTCSTY: #line {{[0-9]+}} "{{.*}}"
//WGNUM: #line {{[0-9]+}} 0
