// Checking a primal substitute synthesizes a higher-order expression even
// when the source has no differentiability attribute or differentiation call.
//TEST:SIMPLE:

float original(float x)
{
    return x * x;
}

[PrimalSubstituteOf(original)]
float primalSubst(float x)
{
    return 2.0f * x * x;
}
