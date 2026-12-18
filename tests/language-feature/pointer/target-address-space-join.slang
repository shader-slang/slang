//TEST:SIMPLE(filecheck=METAL): -target metal -entry sameDevice -O0
//TEST:SIMPLE(filecheck=BAD,exit-code=2): -target spirv -emit-spirv-directly -entry sameDevice -O0
//TEST:SIMPLE(filecheck=BAD,exit-code=2): -target metal -entry differentSpaces -O0

RWStructuredBuffer<int> buf;
RWStructuredBuffer<int> outputBuffer;

[noinline]
int* identity(int* p) { return p; }

// The first return is known before identity's result reaches the caller.
[noinline]
int* pick(int* a, int* b, bool cond)
{
    if (cond)
        return a;
    return identity(b);
}

[noinline]
int readJoined(int* p) { return *p; }

// Both orders must select the same reader on Metal. On SPIR-V the physical pointer
// and the descriptor-backed element have incompatible storage classes.
// METAL-LABEL: sameDevice
// METAL: [[READ:readJoined[a-zA-Z0-9_]*]](
// METAL: [[READ]](
// BAD: error[E58003]: inconsistent pointer address space
[shader("compute")]
[numthreads(1, 1, 1)]
void sameDevice(uint3 tid : SV_DispatchThreadID, uniform int* devicePtr)
{
    int a = readJoined(pick(devicePtr, __getAddress(buf[0]), tid.x == 0));
    int b = readJoined(pick(__getAddress(buf[1]), devicePtr, tid.x == 0));
    outputBuffer[tid.x] = a + b;
}

// Take the address through an inout parameter so the Metal front end accepts it.
// The local and device pointers must still conflict when the IR pass specializes pick.
[noinline]
int readLocal(inout int value, bool cond)
{
    return *pick(__getAddress(buf[0]), __getAddress(value), cond);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void differentSpaces(uint3 tid : SV_DispatchThreadID)
{
    int localValue = int(tid.x);
    outputBuffer[tid.x] = readLocal(localValue, tid.x == 0);
}
