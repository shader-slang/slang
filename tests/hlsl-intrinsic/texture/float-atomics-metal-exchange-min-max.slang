// Metal has no floating-point texture atomics. An exchange, add, min or max on a float texel, or
// an add on a float typed buffer (an MSL texture_buffer), gets one error with the reason that
// fits: min and max keep their own reason. Before the IR check covered these, the emitter also
// reported some of them, so each check also makes sure the error is not repeated.

//TEST:SIMPLE(filecheck=XCHG,exit-code=2):-target metal -entry exchangeMain -stage compute
//TEST:SIMPLE(filecheck=MIN,exit-code=2):-target metal -entry minMain -stage compute
//TEST:SIMPLE(filecheck=MAX,exit-code=2):-target metal -entry maxMain -stage compute
//TEST:SIMPLE(filecheck=ADD,exit-code=2):-target metal -entry addMain -stage compute
//TEST:SIMPLE(filecheck=BUFADD,exit-code=2):-target metal -entry bufferAddMain -stage compute

[format("r32f")]
globallycoherent RWTexture2D<float> t;

RWBuffer<float> floatTypedBuffer;

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void exchangeMain(uint3 tid: SV_DispatchThreadID)
{
    float originalValue;
    InterlockedExchange(t[uint2(1, 0)], 1.0, originalValue);
    outputBuffer[0] = originalValue;
}

// XCHG: error[E55204]
// XCHG-NOT: E55204

[numthreads(1, 1, 1)]
void minMain(uint3 tid: SV_DispatchThreadID)
{
    InterlockedMin(t[uint2(1, 0)], 1.0);
}

// MIN: error[E55204]
// MIN: floating point atomic min or max
// MIN-NOT: E55204

[numthreads(1, 1, 1)]
void maxMain(uint3 tid: SV_DispatchThreadID)
{
    InterlockedMax(t[uint2(1, 0)], 1.0);
}

// MAX: error[E55204]
// MAX: floating point atomic min or max
// MAX-NOT: E55204

[numthreads(1, 1, 1)]
void addMain(uint3 tid: SV_DispatchThreadID)
{
    float originalValue;
    InterlockedAdd(t[uint2(1, 0)], 1.0, originalValue);
    outputBuffer[0] = originalValue;
}

// ADD: error[E55204]
// ADD: floating point atomic operation on a texture
// ADD-NOT: E55204

[numthreads(1, 1, 1)]
void bufferAddMain(uint3 tid: SV_DispatchThreadID)
{
    float originalValue;
    InterlockedAdd(floatTypedBuffer[0], 1.0, originalValue);
    outputBuffer[0] = originalValue;
}

// BUFADD: error[E55204]
// BUFADD: floating point atomic operation on a texture
// BUFADD-NOT: E55204
