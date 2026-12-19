//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute

// On a CPU-like target neither `checkGetStringHashInsts` nor `performTypeInlining` runs -- both are
// gated on the same `!isCpuLikeTarget(...)` predicate -- so the pass that would fold this argument
// into a literal never runs, and the pass that would reject it never runs either. A non-literal
// operand is therefore the ordinary shape of legal code here rather than a broken invariant, and the
// emitter's own test of the operand is all that stands between it and reading another instruction's
// storage as string data. `tests/bugs/string-inline.slang` disables its `-cpu` and `-llvm`
// directives against the same gap.
//
// The test compiles for a host target, where a `String` is a value of the program. A target that
// is built from kernel C++, such as `host-callable`, rejects the `String` variable itself (E55213).
//
// The check below matches two diagnostics: the getStringHash rejection this test is about (E99999 --
// the emitter cannot report the checker's E41023 because the checker is skipped here), and the
// incidental E40100, which host-cpp emits because it renames the `main` entry point. The
// exhaustive `diag=` test form requires both to be annotated.

RWStructuredBuffer<uint> outputBuffer;
uniform int sel;

[numthreads(1, 1, 1)]
void main()
{
    String s = sel > 0 ? "aaa" : "bbb";
    outputBuffer[0] = getStringHash(s);
//CHECK:                           ^ E99999
//CHECK: E40100
}
