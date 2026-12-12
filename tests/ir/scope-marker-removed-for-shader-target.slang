//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=LINKED):-target hlsl -stage compute -entry computeMain -dump-ir-after removeLifetimeMarkers

// Checks that the scope markers of local variables and the temp scopes of full expressions
// reach no pass of a target that has no class instances. Lowering marks the end of the scope
// of a local variable whose type is a generic parameter or an interface with
// `keepAliveUntilHere`, and holds the result of a call that has such a type in the temp scope
// of its full expression, because such a value can hold a class reference once the code is
// specialized. A shader target has no reference to release, and removes the markers and the
// scopes right after linking.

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

T identity<T>(T value)
{
    return value;
}

// LOWER-LABEL: nameHint("applyScale")
// LOWER: beginTempScope
// LOWER: holdLifetimeInTempScope(
// LOWER: endTempScope(
// LOWER: keepAliveUntilHere(
//
// LINKED: nameHint("applyScale")
// LINKED-NOT: keepAliveUntilHere
// LINKED-NOT: TempScope
// LINKED: return_val
float applyScale<T : IScale>(T scaler, float x)
{
    T copy = scaler;
    return identity(copy).scale(x);
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Twice twice;
    outputBuffer[0] = applyScale(twice, 3.0);
}
