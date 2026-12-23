// The lattice holds constant vector make trees, so a scalar-result `bit_cast` of a constant
// vector reaches the scalar bit-cast evaluator with a composite constant. The evaluator's
// guard treats that as not a value it can consume, so the bit-cast stays unfolded; composite
// casts have a separate cause (shader-slang/slang#13444).
//TEST:SIMPLE(filecheck=CHECK): -target cuda -entry computeMain -stage compute -dump-ir-after simplifyIR

RWStructuredBuffer<uint64_t> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    const uint64_t bits = bit_cast<uint64_t>(float2(1.0f, 2.0f));
    //CHECK: bitCast(
    outputBuffer[0] = bits;
}
