// Regression test for https://github.com/shader-slang/slang/issues/13994
//
// Folding the 64-bit vector corner `INT64_MIN / -1` (and `% -1`) used to SIGFPE
// slangc at `-O1`, inside the SPIRV-Tools constant-folding rules for OpSDiv and
// OpSRem: they evaluated the division on the host, where `INT64_MIN / -1`
// overflows and traps. (Upstream hardened its OpSMod rule the same way, but
// Slang maps `%` to OpSRem and never emits OpSMod, so that rule is unreachable
// from Slang codegen.) Slang leaves the vector form unfolded in its own IR, so
// the raw OpSDiv and OpSRem reach the SPIRV-Tools optimizer that Slang's `-O1`
// runs over the emitted module; before the SPIRV-Tools fix, folding them
// trapped the process. The corner is undefined by the SPIR-V spec, so this
// test only requires the optimized SPIR-V compilation to succeed; it does not
// check the folded value. The division and remainder results must both stay
// live through the optimizer, hence the stores.
//
// The operands are the issue's reproducer, verbatim: each vector pairs the
// undefined corner in component 0 with a well-defined lane in component 1
// (`4 / 2` and `4 % 2`). `INT64_MIN` is spelled `-9223372036854775807ll - 1ll`
// rather than `-9223372036854775808ll`, a literal that does not fit in a
// signed 64-bit integer.

//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute -O1

// SPIRV: OpEntryPoint

RWStructuredBuffer<int64_t2> outBuf;

[numthreads(1,1,1)]
void computeMain()
{
    int64_t2 a = int64_t2(-9223372036854775807ll - 1ll, 4ll);
    int64_t2 b = int64_t2(-1ll, 2ll);
    outBuf[0] = a / b;
    outBuf[1] = a % b;
}
