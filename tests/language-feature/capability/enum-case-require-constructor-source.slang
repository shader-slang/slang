//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry hlslMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CONSTRUCTOR,non-exhaustive):-target spirv -entry constructorMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=ENUM_IDENTITY,non-exhaustive):-target spirv -entry enumIdentityMain -stage compute
// non-exhaustive: capability errors also include declaration/use notes.

enum Mode
{
    [require(hlsl)] A = 0,
}

struct Holder<let V : Mode>
{
    int payload;
}

int readValue<let V : Mode>() { return int(V); }

int construct()
{
    return Holder<Mode.A>(7).payload;
}

int enumIdentity()
{
    return readValue<Mode(Mode.A)>();
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void constructorMain()
//CONSTRUCTOR: entrypoint 'constructorMain' uses features that are not available
{
    outputBuffer[0] = construct();
}

[numthreads(1, 1, 1)]
void enumIdentityMain()
//ENUM_IDENTITY: entrypoint 'enumIdentityMain' uses features that are not available
{
    outputBuffer[0] = enumIdentity();
}

// HLSL: void hlslMain
[numthreads(1, 1, 1)]
void hlslMain()
{
    outputBuffer[0] = construct();
    outputBuffer[1] = enumIdentity();
}
