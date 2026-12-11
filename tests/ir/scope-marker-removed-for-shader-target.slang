//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=LINKED):-target hlsl -stage compute -entry computeMain -dump-ir-after removeKeepAliveMarkers

// Checks that the scope markers of local variables reach no pass of a target that has no
// class instances. Lowering marks the end of the scope of a local variable whose type is a
// generic parameter or an interface with `keepAliveUntilHere`, because such a variable can
// hold a class reference once the code is specialized. A shader target has no reference to
// release, and removes the markers right after linking.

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

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Twice twice;
    outputBuffer[0] = applyScale(twice, 3.0);
}
