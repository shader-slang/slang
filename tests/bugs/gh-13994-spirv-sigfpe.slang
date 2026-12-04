// Regression test for https://github.com/shader-slang/slang/issues/13994
//
// Folding the 64-bit vector corner `INT64_MIN / -1` (and `% -1`) used to SIGFPE
// slangc at `-O1`, inside the SPIRV-Tools constant-folding rules for OpSDiv /
// OpSRem / OpSMod: they evaluated the division on the host, where `INT64_MIN /
// -1` overflows and traps. Slang leaves the vector form unfolded in its own
// IR, so the raw OpSDiv reaches the SPIRV-Tools optimizer that Slang's `-O1`
// runs over the emitted module, and crashed there. The corner is undefined by
// the SPIR-V spec, so this test only requires the optimized SPIR-V compilation
// to succeed; it does not check the folded value. The division must stay live
// through the optimizer, hence the stores.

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
