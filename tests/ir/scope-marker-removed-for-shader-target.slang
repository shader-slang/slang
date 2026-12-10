//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=LINKED):-target hlsl -stage compute -entry computeMain -dump-ir-after removeKeepAliveMarkers
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry computeMain

// Checks that the markers of local variables and temporaries reach no pass of a target that
// has no class instances. Lowering marks the end of the scope of a local variable, and the end
// of the full expression of a temporary, with `keepAliveUntilHere` when the type of the value
// is a generic parameter or an interface, because such a value can hold a class reference once
// the code is specialized. A shader target has no reference to release, and removes the
// markers right after linking.

interface IScale
{
    float scale(float x);
}

struct Twice : IScale
{
    float scale(float x)
    {
        return 2.0 * x;
    }
}

// LOWER-LABEL: nameHint("applyScale")
// LOWER: keepAliveUntilHere(
//
// LINKED: nameHint("applyScale")
// LINKED-NOT: keepAliveUntilHere
float applyScale<T : IScale>(T scaler, float x)
{
    T copy = scaler;
    return copy.scale(x);
}

T pick<T : IScale>(T scaler)
{
    return scaler;
}

// The result of `pick` is a temporary in an operand that only one path evaluates, so lowering
// carries it to the end of the full expression in an `Optional`. Nothing uses that value once
// the marker is removed, so it does not reach the generated code.
//
// LOWER-LABEL: nameHint("scaleIf")
// LOWER: makeOptionalValue(
// LOWER: keepAliveUntilHere(
//
// HLSL-NOT: Optional
// HLSL: computeMain
// HLSL-NOT: Optional
float scaleIf<T : IScale>(T scaler, bool flag, float x)
{
    return x + (flag ? pick(scaler).scale(x) : 0.0);
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 threadID : SV_DispatchThreadID)
{
    Twice twice;
    outputBuffer[0] = applyScale(twice, 3.0) + scaleIf(twice, threadID.x > 0, 2.0);
}
