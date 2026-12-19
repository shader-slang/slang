//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/generated/design/ir-reference/values.md#memory
//META: doc_section_digest=f662fb7782cd3fc576fa13c3285e3f58c0e5cf06b8fc8ea778138d3616c5a4bf
//META: purpose=Pointer `operator+` lowers to `getOffsetPtr(base, offset)`, which advances a pointer by a count of elements rather than by bytes and is a different opcode from `getElementPtr`.
//META: intent=functional
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that adding an integer to a pointer is its own opcode and
// that it composes with, rather than replaces, element addressing.
// `__getAddress(arr[0])` first produces a `getElementPtr` wrapped in an
// `assumeAddress` alias; adding 2 to that pointer must then produce
// `getOffsetPtr`, and dereferencing the result must read through the
// offset pointer. CHECK asserts that exact four-step chain —
// `getElementPtr`, `assumeAddress`, `getOffsetPtr(%p, 2 : Int)`,
// `load(%q)` — so a lowering that folded the offset back into the
// element index would be caught.

//TEST:SIMPLE(filecheck=IR):-target cpp -dump-ir -o - -stage compute -entry main

uniform int a;
uniform RWStructuredBuffer<int> buf;

[numthreads(1, 1, 1)]
void main()
{
    int arr[4] = { a, a + 1, a + 2, a + 3 };
    int* p = __getAddress(arr[0]);
    int* q = p + 2;
    buf[0] = *q;
}

// IR-LABEL: func %main
// IR: let{{.*}}= getElementPtr(%arr, 0 : Int)
// IR: let  %p{{.*}}= assumeAddress({{.*}})
// IR: let  %q{{.*}}= getOffsetPtr(%p, 2 : Int)
// IR: load(%q)
